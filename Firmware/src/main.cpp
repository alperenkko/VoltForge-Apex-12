// =====================================================================
// VoltForge Apex 12 - TEST FIRMWARE (bench use only)
//
// Build one binary per board with PlatformIO:
//   pio run -e display -t upload
//   pio run -e vcu     -t upload
//
// SAFETY: this is a test harness for sensors and the UART link.
//        It must NOT be the only thing between you and a live motor.
//        Throttle and the physical brake must remain hardwired to the
//        commercial controller. See firmware/README.md.
// =====================================================================

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <protocol.h>

#ifndef BOARD_ROLE
#define BOARD_ROLE 1
#endif

static VFLink link(Serial1);
static uint32_t txSeq = 0;
static uint32_t lastPeerHb = 0;

static void sendHeartbeat() {
  link.send("HB", String(txSeq++));
}

static void noteHeartbeat() {
  lastPeerHb = millis();
}

static bool peerAlive() {
  return (millis() - lastPeerHb) < LINK_TIMEOUT_MS;
}

// =====================================================================
// 0. LINK TEST ONLY - set LINK_TEST_ONLY 1 in config.h
// =====================================================================
#if LINK_TEST_ONLY

void setup() {
  Serial.begin(115200);
  link.begin();
  Serial.println("VF link test. Open both serial monitors.");
}

void loop() {
  static uint32_t tPing = 0;
  if (millis() - tPing > 500) {
    tPing = millis();
    link.send("PING", String(millis()));
    Serial.println("> PING sent");
  }

  VFFrame f;
  while (link.read(f)) {
    Serial.print("< got ");
    Serial.print(f.type);
    Serial.print(" [");
    for (uint8_t i = 0; i < f.count; i++) {
      if (i) Serial.print(",");
      Serial.print(f.fields[i]);
    }
    Serial.println("]");
    noteHeartbeat();
  }

  static uint32_t tWarn = 0;
  if (!peerAlive() && millis() - tWarn > 2000) {
    tWarn = millis();
    Serial.println("! LINK LOST - check TX/RX crossover and GND");
  }
}

// =====================================================================
// 1. DISPLAY UNIT (handlebars)
//    PN532 NFC + 2" SPI TFT + 1.8" I2C display + gear buttons
// =====================================================================
#elif BOARD_ROLE == 1

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_PN532.h>

static Adafruit_ST7789 tft(TFT2_CS_PIN, TFT2_DC_PIN, TFT2_RST_PIN);
static Adafruit_ST7789 tft1(TFT1_CS_PIN, TFT1_DC_PIN, TFT1_RST_PIN);
static Adafruit_PN532 nfc(PN532_IRQ_PIN, PN532_RST_PIN);

static Telemetry tel;
static uint8_t gear = 1;
static uint8_t lightMode = 1;
static uint8_t alarmArmed = 0;
static uint8_t buzzer = 0;

static void drawTft() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);

  tft.setTextSize(3);
  tft.setCursor(12, 12);
  tft.print(tel.speed, 1);
  tft.setTextSize(1);
  tft.print(" km/h");

  tft.setTextSize(2);
  tft.setCursor(12, 62);
  tft.print("SOC ");
  tft.print(tel.soc, 0);
  tft.print("%   ");
  tft.print(tel.volt, 1);
  tft.print("V");

  tft.setTextSize(1);
  tft.setCursor(12, 100);
  tft.print("CUR "); tft.print(tel.current, 1);
  tft.print("A   GEAR "); tft.print(tel.gear);
  tft.setCursor(12, 118);
  tft.print("BAT "); tft.print(tel.tBat, 0);
  tft.print("C  MOT "); tft.print(tel.tMotor, 0);
  tft.print("C  CTR "); tft.print(tel.tCtrl, 0);
  tft.print("C");
  tft.setCursor(12, 136);
  tft.print("LEAN "); tft.print(tel.lean, 1);
  tft.print("deg  BRAKE "); tft.print(tel.brake ? "ON" : "off");
  tft.setCursor(12, 154);
  tft.print("ALARM "); tft.print(tel.alarm ? "ARMED" : "off");
  tft.print("   LIGHT "); tft.print(tel.light);

  tft.setCursor(12, 190);
  if (peerAlive()) {
    tft.setTextColor(ST77XX_GREEN);
    tft.print("VCU LINK OK");
  } else {
    tft.setTextColor(ST77XX_RED);
    tft.print("VCU LINK LOST - FAIL SAFE");
  }
}

static void drawTft1() {
  tft1.fillScreen(ST77XX_BLACK);
  tft1.setTextColor(ST77XX_WHITE);
  tft1.setTextSize(2);
  tft1.setCursor(10, 12);
  tft1.print("VOLT  "); tft1.print(tel.volt, 1); tft1.print(" V");
  tft1.setCursor(10, 48);
  tft1.print("CURR  "); tft1.print(tel.current, 1); tft1.print(" A");
  tft1.setCursor(10, 84);
  tft1.print("SOC   "); tft1.print(tel.soc, 0); tft1.print(" %");
  tft1.setCursor(10, 120);
  tft1.print("GEAR  "); tft1.print(tel.gear);
  tft1.setCursor(10, 156);
  tft1.print("BRAKE "); tft1.print(tel.brake ? "ON" : "off");
  tft1.setCursor(10, 192);
  tft1.print("LIGHT "); tft1.print(tel.light);
  tft1.setTextSize(1);
  tft1.setCursor(10, 230);
  tft1.print("TEMP B/M/C: "); tft1.print(tel.tBat, 0);
  tft1.print("/"); tft1.print(tel.tMotor, 0);
  tft1.print("/"); tft1.print(tel.tCtrl, 0); tft1.print(" C");
  tft1.setCursor(10, 248);
  if (peerAlive()) { tft1.setTextColor(ST77XX_GREEN); tft1.print("VCU LINK OK"); }
  else { tft1.setTextColor(ST77XX_RED); tft1.print("VCU LINK LOST"); }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(I2C_FREQ);

  SPI.begin(TFT2_SCK_PIN, -1, TFT2_MOSI_PIN, TFT2_CS_PIN); // SCL=12, SDA=11
  link.begin();

  tft.init(240, 320);   // ST7789VW 2.0"
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);
  tft1.init(240, 320);
  tft1.setRotation(1);
  tft1.fillScreen(ST77XX_BLACK);

  pinMode(BTN_UP_PIN, INPUT_PULLUP);
  pinMode(BTN_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  nfc.begin();
  if (!nfc.getFirmwareVersion()) {
    Serial.println("! PN532 not found");
  } else {
    nfc.SAMConfig();
    Serial.println("PN532 ready");
  }

  Serial.println("Display unit ready");
}

void loop() {
  VFFrame f;
  while (link.read(f)) {
    if (f.type == "TEL") {
      decodeTelemetry(f, tel);
      noteHeartbeat();
    } else if (f.type == "HB") {
      noteHeartbeat();
    }
  }

  // --- gear / light buttons (active low) ----------------------------
  static bool lastUp = HIGH, lastDown = HIGH, lastMode = HIGH;
  bool up = digitalRead(BTN_UP_PIN);
  bool down = digitalRead(BTN_DOWN_PIN);
  bool mode = digitalRead(BTN_MODE_PIN);

  if (up == LOW && lastUp == HIGH) {
    gear = constrain(gear + 1, 1, 5);
    buzzer = 1;
  }
  if (down == LOW && lastDown == HIGH) {
    gear = constrain(gear - 1, 1, 5);
    buzzer = 1;
  }
  if (mode == LOW && lastMode == HIGH) {
    lightMode = (lightMode + 1) % 6;
    buzzer = 1;
  }
  lastUp = up; lastDown = down; lastMode = mode;

  // --- send commands to VCU -----------------------------------------
  static uint32_t tCmd = 0;
  if (millis() - tCmd > TELEMETRY_INTERVAL_MS) {
    tCmd = millis();
    link.send("CMD", String(gear) + "," + String(lightMode) + ","
                   + String(alarmArmed) + "," + String(buzzer));
    buzzer = 0;
  }
  static uint32_t tHb = 0;
  if (millis() - tHb > HEARTBEAT_INTERVAL_MS) {
    tHb = millis();
    sendHeartbeat();
  }

  // --- NFC card -> arm/disarm ---------------------------------------
  static uint32_t tNfc = 0;
  if (millis() - tNfc > 250) {
    tNfc = millis();
    uint8_t uid[7] = {0};
    uint8_t uidLen = 0;
    if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, 50)) {
      String uidHex = "";
      for (uint8_t i = 0; i < uidLen; i++) {
        char b[4];
        snprintf(b, sizeof(b), "%02X", uid[i]);
        if (i) uidHex += ":";
        uidHex += b;
      }
      alarmArmed ^= 1;
      link.send("AUTH", uidHex + "," + String(alarmArmed));
      buzzer = 1;
      Serial.print("NFC "); Serial.print(uidHex);
      Serial.print(" alarm="); Serial.println(alarmArmed);
    }
  }

  // --- draw at 5 Hz --------------------------------------------------
  static uint32_t tDraw = 0;
  if (millis() - tDraw > 200) {
    tDraw = millis();
    drawTft();
    drawTft1();
  }

  static uint32_t tBeep = 0;
  if (buzzer && millis() - tBeep > 60) {
    tBeep = millis();
    digitalWrite(BUZZER_PIN, !digitalRead(BUZZER_PIN));
  } else if (!buzzer) {
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// =====================================================================
// 2. VCU (main body)
//    Brake switch + NTC + INA226 + hall speed + LSM6DS3 + WS2812B
// =====================================================================
#else

#include <Adafruit_INA226.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_LSM6DS3.h>
#include <Adafruit_NeoPixel.h>

enum LightMode : uint8_t {
  LIGHT_OFF = 0,
  LIGHT_STATIC = 1,
  LIGHT_BRAKE = 2,
  LIGHT_ALARM = 3,
  LIGHT_LEFT = 4,
  LIGHT_RIGHT = 5
};

static Adafruit_INA226 ina;
static Adafruit_LSM6DS3 lsm;
static Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

static volatile uint32_t hallPulses = 0;
static void IRAM_ATTR onHall() { hallPulses++; }

static Telemetry tel;
static uint8_t lightMode = LIGHT_STATIC;
static uint8_t gear = 1;
static uint8_t alarmArmed = 0;
static uint8_t buzzer = 0;
static bool brakeNow = false;
static float speedKmh = 0;
static float socPct = 100;
static float leanDeg = 0;

// 24S LiFePO4 OCV estimate (used only at boot / as a sanity clamp).
static float socFromVoltage(float v) {
  if (v >= 83.0f) return 100;
  if (v >= 80.0f) return 90;
  if (v >= 78.5f) return 75;
  if (v >= 77.0f) return 55;
  if (v >= 75.0f) return 35;
  if (v >= 72.0f) return 15;
  if (v >= PACK_EMPTY_V) return 5;
  return 0;
}

// Divider: 10k NTC to GND, 10k reference to 3.3V.
static float readNtc(uint8_t pin) {
  int mv = analogReadMilliVolts(pin);
  float v = mv / 1000.0f;
  if (v <= 0.01f || v >= 3.29f) return -40;  // open/short
  float r = 10000.0f * v / (3.3f - v);
  float t = 1.0f / (1.0f / 298.15f + log(r / 10000.0f) / 3950.0f);
  return t - 273.15f;
}

// Pack voltage via 100k/3.3k divider. Averages 16 samples.
static float readPackVoltage() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 16; i++) sum += analogReadMilliVolts(VOLT_SENSE_PIN);
  return (sum / 16.0f) / 1000.0f * DIVIDER_RATIO;
}

static void updateLights(uint32_t now) {
  bool blink = ((now / 400) % 2) == 0;
  strip.clear();
  for (int i = 0; i < NUM_LEDS; i++) {
    uint32_t c = 0;
    switch (lightMode) {
      case LIGHT_OFF:    c = 0; break;
      case LIGHT_STATIC: c = strip.Color(45, 45, 45); break;
      case LIGHT_BRAKE:
        c = brakeNow ? strip.Color(140, 0, 0) : strip.Color(45, 45, 45);
        break;
      case LIGHT_ALARM:
        c = blink ? strip.Color(170, 0, 0) : 0;
        break;
      case LIGHT_LEFT:
        c = (i < NUM_LEDS / 2 && blink) ? strip.Color(140, 70, 0)
                                        : strip.Color(30, 30, 30);
        break;
      case LIGHT_RIGHT:
        c = (i >= NUM_LEDS / 2 && blink) ? strip.Color(140, 70, 0)
                                         : strip.Color(30, 30, 30);
        break;
    }
    strip.setPixelColor(i, c);
  }
  strip.show();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(I2C_FREQ);
  link.begin();

  pinMode(NTC_BAT_PIN, INPUT);
  pinMode(NTC_MOTOR_PIN, INPUT);
  pinMode(NTC_CTRL_PIN, INPUT);
  pinMode(NTC_SPARE_PIN, INPUT);
  pinMode(VOLT_SENSE_PIN, INPUT);
  pinMode(BRAKE_SW_PIN, INPUT_PULLUP);
  pinMode(BRAKE_OUT_PIN, OUTPUT);
  pinMode(HORN_OUT_PIN, OUTPUT);
  pinMode(IGNITION_PIN, OUTPUT);
  digitalWrite(BRAKE_OUT_PIN, LOW);
  digitalWrite(HORN_OUT_PIN, LOW);
  digitalWrite(IGNITION_PIN, LOW);  // relay open at boot: requires NFC unlock

  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onHall, RISING);

  strip.begin();
  strip.setBrightness(60);
  updateLights(millis());

  // If your INA226 breakout is at 0x40, change INA226_ADDR in config.h.
  if (!ina.begin(INA226_ADDR, &Wire)) {
    Serial.println("! INA226 not found");
  } else {
    // External 500 uOhm shunt is in series with the battery GND return.
    // INA226 VIN+/- are across the shunt. Vbus is NOT connected to 72 V.
    ina.setShunt(SHUNT_OHMS, SHUNT_MAX_A);
  }

  if (!lsm.begin()) {
    Serial.println("! LSM6DS3 not found");
  }

  socPct = socFromVoltage(readPackVoltage());

  Serial.println("VCU ready");
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastLoop = now;
  float dt = (now - lastLoop) / 1000.0f;
  lastLoop = now;
  if (dt > 1.0f) dt = 1.0f;

  // --- read frames from display -------------------------------------
  VFFrame f;
  while (link.read(f)) {
    if (f.type == "CMD") {
      gear = (uint8_t)vfF(f, 0);
      lightMode = (uint8_t)vfF(f, 1);
      alarmArmed = (uint8_t)vfF(f, 2);
      buzzer = (uint8_t)vfF(f, 3);
      noteHeartbeat();
    } else if (f.type == "AUTH") {
      alarmArmed = (uint8_t)vfF(f, 1);
      noteHeartbeat();
      Serial.print("AUTH accepted, alarm="); Serial.println(alarmArmed);
    } else if (f.type == "HB") {
      noteHeartbeat();
    }
  }

  // --- FAIL SAFE: link lost -> legal static lights, alarm off -------
  // Brake light still follows the physical switch (hardwired path).
  if (!peerAlive()) {
    lightMode = LIGHT_STATIC;
    alarmArmed = 0;
  }

  // --- sensors -------------------------------------------------------
  brakeNow = (digitalRead(BRAKE_SW_PIN) == LOW);
  float volt = readPackVoltage();               // divider on GPIO5, NOT INA226 Vbus
  float current = ina.getCurrent() / 1000.0f;  // mA -> A
  float tBat = readNtc(NTC_BAT_PIN);
  float tMotor = readNtc(NTC_MOTOR_PIN);
  float tCtrl = readNtc(NTC_CTRL_PIN);

  sensors_event_t accel, gyro;
  lsm.getEvent(&accel, &gyro, nullptr, nullptr);
  leanDeg = atan2(accel.acceleration.x, accel.acceleration.z) * 180.0f / PI;

  // Coulomb counting + full-charge reset
  socPct -= current * dt / 3600.0f / BATTERY_CAPACITY_AH * 100.0f;
  socPct = constrain(socPct, 0, 100);
  static float fullSeconds = 0;
  if (volt > 86.0f && fabs(current) < 0.5f) fullSeconds += dt;
  else fullSeconds = 0;
  if (fullSeconds > 30) { socPct = 100; fullSeconds = 0; }

  static uint32_t lastSpeed = now;
  if (now - lastSpeed >= 500) {
    noInterrupts();
    uint32_t pulses = hallPulses;
    hallPulses = 0;
    interrupts();
    float revs = pulses / PULSES_PER_WHEEL_REV;
    float metres = revs * WHEEL_CIRCUMFERENCE_M;
    float instant = metres / ((now - lastSpeed) / 1000.0f) * 3.6f;
    speedKmh = speedKmh * 0.6f + instant * 0.4f;
    lastSpeed = now;
  }

  // --- outputs -------------------------------------------------------
  digitalWrite(BRAKE_OUT_PIN, brakeNow ? HIGH : LOW);
  bool motion = fabs(accel.acceleration.x) > 1.5f ||
                fabs(accel.acceleration.y) > 1.5f;
  digitalWrite(HORN_OUT_PIN, (alarmArmed && motion) ? HIGH : LOW);
  digitalWrite(IGNITION_PIN, (!alarmArmed && peerAlive()) ? HIGH : LOW);
  updateLights(now);

  // --- faults --------------------------------------------------------
  uint16_t faults = 0;
  if (tBat > 60 || tMotor > 100 || tCtrl > 90) faults |= 1 << 0;
  if (volt < PACK_EMPTY_V) faults |= 1 << 1;
  if (!peerAlive()) faults |= 1 << 2;

  // --- telemetry to display ------------------------------------------
  tel.seq = txSeq++;
  tel.speed = speedKmh;
  tel.volt = volt;
  tel.current = current;
  tel.soc = socPct;
  tel.tBat = tBat;
  tel.tMotor = tMotor;
  tel.tCtrl = tCtrl;
  tel.lean = leanDeg;
  tel.gear = gear;
  tel.brake = brakeNow ? 1 : 0;
  tel.light = lightMode;
  tel.alarm = alarmArmed;
  tel.faults = faults;

  static uint32_t tTel = 0;
  if (now - tTel >= TELEMETRY_INTERVAL_MS) {
    tTel = now;
    link.send("TEL", encodeTelemetry(tel));
  }
  static uint32_t tHb = 0;
  if (now - tHb >= HEARTBEAT_INTERVAL_MS) {
    tHb = now;
    sendHeartbeat();
  }

  static uint32_t tDebug = 0;
  if (now - tDebug > 1000) {
    tDebug = now;
    Serial.print(speedKmh, 1); Serial.print(" km/h  ");
    Serial.print(volt, 1); Serial.print(" V  ");
    Serial.print(current, 1); Serial.print(" A  ");
    Serial.print(socPct, 0); Serial.print("%  link=");
    Serial.println(peerAlive() ? "OK" : "LOST");
  }
}

#endif
