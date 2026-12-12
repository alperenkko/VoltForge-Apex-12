/*
  VoltForge Apex 12 - TEST FIRMWARE (single-file Arduino IDE sketch)
  =================================================================

  TWO BOARDS, ONE FILE. Flash it twice:

    1. Set BOARD_ROLE 1 below -> flash the HANDLEBAR unit.
    2. Set BOARD_ROLE 2 below -> flash the MAIN/VCU unit.

  Board:  Tools > Board > esp32 > "ESP32S3 Dev Module"
          Flash Size 16MB, PSRAM "OPI" (N16R8), Upload Speed 921600

  Libraries (Tools > Manage Libraries):
    - Adafruit GFX Library
    - Adafruit ILI9341
    - Adafruit SSD1306
    - Adafruit PN532
    - Adafruit INA226
    - Adafruit LSM6DS
    - Adafruit NeoPixel
    - Adafruit Unified Sensor

  ------------------------------------------------------------------
  SAFETY: bench test only. Throttle and the physical brake MUST stay
  hardwired to the commercial controller. The ESP32 never drives the
  motor. The brake GPIO here drives the brake LIGHT only. NFC does not
  immobilize anything by itself - it must cut the controller ignition
  or a DC contactor in the real build. Do not ride on this firmware.
  ------------------------------------------------------------------
*/

// ===================== USER SETTINGS ================================
#define BOARD_ROLE 1        // 1 = display/handlebar, 2 = VCU/main
#define LINK_TEST_ONLY 0    // 1 = minimal "do the boards talk?" test

// ---- UART link: CROSS TX/RX, share GND -----------------------------
#define LINK_BAUD      115200
#define LINK_TX_PIN    17
#define LINK_RX_PIN    18

// ---- Shared I2C -----------------------------------------------------
#define I2C_SDA_PIN    8
#define I2C_SCL_PIN    9

// ---- Display unit pins ----------------------------------------------
// 2" SPI TFT (ILI9341 class)
#define TFT2_CS_PIN    10
#define TFT2_DC_PIN    14
#define TFT2_MOSI_PIN  11
#define TFT2_MISO_PIN  13
#define TFT2_SCK_PIN   12
#define TFT2_RST_PIN   15
#define TFT2_BL_PIN    16
// 1.8" I2C panel
#define OLED_ADDR      0x3C
// PN532
#define PN532_IRQ_PIN  4
#define PN532_RST_PIN  5
// Buttons (INPUT_PULLUP, pressed = LOW)
#define BTN_UP_PIN     6
#define BTN_DOWN_PIN   7
#define BTN_MODE_PIN   20
#define BUZZER_PIN     21

// ---- VCU pins -------------------------------------------------------
#define LED_PIN        2
#define NUM_LEDS       60
#define NTC_BAT_PIN    1
#define NTC_MOTOR_PIN  39
#define NTC_CTRL_PIN   40
#define NTC_SPARE_PIN  41
#define INA226_ADDR    0x44     // scan first! many boards are 0x40
#define LSM6DS3_ADDR   0x6B     // scan first! 0x6A is also common
#define HALL_PIN       42
#define BRAKE_SW_PIN   43
#define BRAKE_OUT_PIN  44       // brake LIGHT, not motor brake
#define HORN_OUT_PIN   45

// ---- Calibration -----------------------------------------------------
#define WHEEL_CIRCUMFERENCE_M  0.96f   // 12" wheel
#define PULSES_PER_WHEEL_REV   60.0f   // CALIBRATE this for your motor
#define BATTERY_CAPACITY_AH    30.0f
#define PACK_FULL_V            87.6f   // 24S LiFePO4
#define PACK_EMPTY_V           67.2f

// ---- Timing ----------------------------------------------------------
#define TELEMETRY_INTERVAL_MS  100
#define HEARTBEAT_INTERVAL_MS  200
#define LINK_TIMEOUT_MS        1200

#if BOARD_ROLE != 1 && BOARD_ROLE != 2
#error "BOARD_ROLE must be 1 (display) or 2 (VCU)"
#endif

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>

// =====================================================================
// PROTOCOL:  VF,<TYPE>,<f1>,<f2>,...*XX\n
// XX = XOR of every char between "VF," and "*", uppercase hex.
//   TEL  VCU->display : seq,speed,volt,current,soc,tBat,tMotor,tCtrl,
//                       lean,gear,brake,light,alarm,faults
//   CMD  display->VCU : gear,light,alarm,buzzer
//   AUTH display->VCU : uidHex,alarm
//   HB   both ways    : counter
// =====================================================================

static String vfBuild(const String& type, const String& payload) {
  String core = type + "," + payload;
  uint8_t x = 0;
  for (uint16_t i = 0; i < core.length(); i++) x ^= (uint8_t)core[i];
  char chk[4];
  snprintf(chk, sizeof(chk), "%02X", x);
  return String("VF,") + core + "*" + String(chk) + "\n";
}

struct VFFrame {
  String type;
  String fields[20];
  uint8_t count = 0;
};

static bool vfParse(const String& line, VFFrame& out) {
  out.count = 0;
  if (!line.startsWith("VF,")) return false;
  int star = line.indexOf('*');
  if (star < 3) return false;
  String core = line.substring(3, star);
  String chk = line.substring(star + 1);
  chk.trim();
  if (chk.length() != 2) return false;
  uint8_t given = (uint8_t)strtoul(chk.c_str(), nullptr, 16);
  uint8_t calc = 0;
  for (uint16_t i = 0; i < core.length(); i++) calc ^= (uint8_t)core[i];
  if (given != calc) return false;                 // corrupted -> drop
  int comma = core.indexOf(',');
  if (comma < 0) { out.type = core; return true; }
  out.type = core.substring(0, comma);
  String rest = core.substring(comma + 1);
  int start = 0;
  while (start <= (int)rest.length() && out.count < 20) {
    int next = rest.indexOf(',', start);
    if (next < 0) { out.fields[out.count++] = rest.substring(start); break; }
    out.fields[out.count++] = rest.substring(start, next);
    start = next + 1;
  }
  return true;
}

static float vfF(const VFFrame& f, uint8_t i) {
  return (i < f.count) ? f.fields[i].toFloat() : 0.0f;
}

class VFLink {
 public:
  VFLink(HardwareSerial& s) : serial(s) {}
  void begin() { serial.begin(LINK_BAUD, SERIAL_8N1, LINK_RX_PIN, LINK_TX_PIN); }
  void send(const String& type, const String& payload) {
    serial.print(vfBuild(type, payload));
  }
  bool read(VFFrame& frame) {
    while (serial.available()) {
      char c = (char)serial.read();
      if (c == '\n') {
        String line = buffer;
        buffer = "";
        line.trim();
        if (line.length()) return vfParse(line, frame);
      } else if (buffer.length() < 180) {
        buffer += c;
      }
    }
    return false;
  }
 private:
  HardwareSerial& serial;
  String buffer;
};

struct Telemetry {
  uint32_t seq = 0;
  float speed = 0, volt = 0, current = 0, soc = 0;
  float tBat = 0, tMotor = 0, tCtrl = 0, lean = 0;
  uint8_t gear = 1, brake = 0, light = 1, alarm = 0;
  uint16_t faults = 0;
};

static void decodeTelemetry(const VFFrame& f, Telemetry& t) {
  t.seq     = (uint32_t)vfF(f, 0);
  t.speed   = vfF(f, 1);
  t.volt    = vfF(f, 2);
  t.current = vfF(f, 3);
  t.soc     = vfF(f, 4);
  t.tBat    = vfF(f, 5);
  t.tMotor  = vfF(f, 6);
  t.tCtrl   = vfF(f, 7);
  t.lean    = vfF(f, 8);
  t.gear    = (uint8_t)vfF(f, 9);
  t.brake   = (uint8_t)vfF(f, 10);
  t.light   = (uint8_t)vfF(f, 11);
  t.alarm   = (uint8_t)vfF(f, 12);
  t.faults  = (uint16_t)vfF(f, 13);
}

static String encodeTelemetry(const Telemetry& t) {
  return String(t.seq) + "," + String(t.speed, 1) + "," + String(t.volt, 1) + ","
       + String(t.current, 1) + "," + String(t.soc, 0) + "," + String(t.tBat, 0) + ","
       + String(t.tMotor, 0) + "," + String(t.tCtrl, 0) + "," + String(t.lean, 1) + ","
       + String(t.gear) + "," + String(t.brake) + "," + String(t.light) + ","
       + String(t.alarm) + "," + String(t.faults);
}

static VFLink link(Serial1);
static uint32_t txSeq = 0;
static uint32_t lastPeerHb = 0;

static void sendHeartbeat() { link.send("HB", String(txSeq++)); }
static void noteHeartbeat() { lastPeerHb = millis(); }
static bool peerAlive() { return (millis() - lastPeerHb) < LINK_TIMEOUT_MS; }

// =====================================================================
// MODE 0: LINK TEST
// =====================================================================
#if LINK_TEST_ONLY

void setup() {
  Serial.begin(115200);
  link.begin();
  Serial.print("VF link test - role ");
  Serial.println(BOARD_ROLE);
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
// ROLE 1: DISPLAY UNIT (handlebar)
// =====================================================================
#elif BOARD_ROLE == 1

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_PN532.h>

static Adafruit_ILI9341 tft(TFT2_CS_PIN, TFT2_DC_PIN, TFT2_MOSI_PIN,
                            TFT2_SCK_PIN, TFT2_RST_PIN);
static Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static Adafruit_PN532 nfc(PN532_IRQ_PIN, PN532_RST_PIN);

static Telemetry tel;
static uint8_t gear = 1, lightMode = 1, alarmArmed = 0, buzzer = 0;

static void drawTft() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(3);
  tft.setCursor(12, 12);
  tft.print(tel.speed, 1);
  tft.setTextSize(1);
  tft.print(" km/h");
  tft.setTextSize(2);
  tft.setCursor(12, 62);
  tft.print("SOC "); tft.print(tel.soc, 0);
  tft.print("%   "); tft.print(tel.volt, 1); tft.print("V");
  tft.setTextSize(1);
  tft.setCursor(12, 100);
  tft.print("CUR "); tft.print(tel.current, 1);
  tft.print("A   GEAR "); tft.print(tel.gear);
  tft.setCursor(12, 118);
  tft.print("BAT "); tft.print(tel.tBat, 0);
  tft.print("C  MOT "); tft.print(tel.tMotor, 0);
  tft.print("C  CTR "); tft.print(tel.tCtrl, 0); tft.print("C");
  tft.setCursor(12, 136);
  tft.print("LEAN "); tft.print(tel.lean, 1);
  tft.print("deg  BRAKE "); tft.print(tel.brake ? "ON" : "off");
  tft.setCursor(12, 154);
  tft.print("ALARM "); tft.print(tel.alarm ? "ARMED" : "off");
  tft.print("   LIGHT "); tft.print(tel.light);
  tft.setCursor(12, 190);
  if (peerAlive()) { tft.setTextColor(ILI9341_GREEN); tft.print("VCU LINK OK"); }
  else { tft.setTextColor(ILI9341_RED); tft.print("VCU LINK LOST - FAIL SAFE"); }
}

static void drawOled() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("SPD "); oled.print(tel.speed, 1); oled.println(" km/h");
  oled.print("SOC "); oled.print(tel.soc, 0); oled.print("%  ");
  oled.print(tel.volt, 1); oled.println("V");
  oled.print("G "); oled.print(tel.gear);
  oled.print("  BRK "); oled.print(tel.brake ? "ON" : "--");
  oled.print("  L "); oled.println(tel.light);
  oled.println(peerAlive() ? "LINK OK" : "LINK LOST");
  oled.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(400000);
  SPI.begin(TFT2_SCK_PIN, TFT2_MISO_PIN, TFT2_MOSI_PIN, TFT2_CS_PIN);
  link.begin();

  pinMode(TFT2_BL_PIN, OUTPUT);
  digitalWrite(TFT2_BL_PIN, HIGH);
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ILI9341_BLACK);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
    Serial.println("! 1.8in display not found at 0x3C");

  pinMode(BTN_UP_PIN, INPUT_PULLUP);
  pinMode(BTN_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  nfc.begin();
  if (!nfc.getFirmwareVersion()) Serial.println("! PN532 not found");
  else { nfc.SAMConfig(); Serial.println("PN532 ready"); }

  Serial.println("Display unit ready");
}

void loop() {
  VFFrame f;
  while (link.read(f)) {
    if (f.type == "TEL") { decodeTelemetry(f, tel); noteHeartbeat(); }
    else if (f.type == "HB") noteHeartbeat();
  }

  static bool lastUp = HIGH, lastDown = HIGH, lastMode = HIGH;
  bool up = digitalRead(BTN_UP_PIN);
  bool down = digitalRead(BTN_DOWN_PIN);
  bool mode = digitalRead(BTN_MODE_PIN);

  if (up == LOW && lastUp == HIGH)    { gear = constrain(gear + 1, 1, 5); buzzer = 1; }
  if (down == LOW && lastDown == HIGH){ gear = constrain(gear - 1, 1, 5); buzzer = 1; }
  if (mode == LOW && lastMode == HIGH){ lightMode = (lightMode + 1) % 6; buzzer = 1; }
  lastUp = up; lastDown = down; lastMode = mode;

  static uint32_t tCmd = 0;
  if (millis() - tCmd > TELEMETRY_INTERVAL_MS) {
    tCmd = millis();
    link.send("CMD", String(gear) + "," + String(lightMode) + ","
                   + String(alarmArmed) + "," + String(buzzer));
    buzzer = 0;
  }
  static uint32_t tHb = 0;
  if (millis() - tHb > HEARTBEAT_INTERVAL_MS) { tHb = millis(); sendHeartbeat(); }

  static uint32_t tNfc = 0;
  if (millis() - tNfc > 250) {
    tNfc = millis();
    uint8_t uid[7] = {0}, uidLen = 0;
    if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, 50)) {
      String uidHex = "";
      for (uint8_t i = 0; i < uidLen; i++) {
        char b[4]; snprintf(b, sizeof(b), "%02X", uid[i]);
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

  static uint32_t tDraw = 0;
  if (millis() - tDraw > 200) { tDraw = millis(); drawTft(); drawOled(); }

  static uint32_t tBeep = 0;
  if (buzzer && millis() - tBeep > 60) {
    tBeep = millis();
    digitalWrite(BUZZER_PIN, !digitalRead(BUZZER_PIN));
  } else if (!buzzer) {
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// =====================================================================
// ROLE 2: VCU (main body)
// =====================================================================
#else

#include <Adafruit_Sensor.h>
#include <Adafruit_LSM6DS3.h>
#include <Adafruit_INA226.h>
#include <Adafruit_NeoPixel.h>

enum LightMode : uint8_t {
  LIGHT_OFF = 0, LIGHT_STATIC = 1, LIGHT_BRAKE = 2,
  LIGHT_ALARM = 3, LIGHT_LEFT = 4, LIGHT_RIGHT = 5
};

static Adafruit_LSM6DS3 lsm;
static Adafruit_INA226 ina;
static Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

static volatile uint32_t hallPulses = 0;
static void IRAM_ATTR onHall() { hallPulses++; }

static Telemetry tel;
static uint8_t lightMode = LIGHT_STATIC, gear = 1, alarmArmed = 0, buzzer = 0;
static bool brakeNow = false;
static float speedKmh = 0, socPct = 100, leanDeg = 0;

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

static float readNtc(uint8_t pin) {
  float v = analogReadMilliVolts(pin) / 1000.0f;
  if (v <= 0.01f || v >= 3.29f) return -40;
  float r = 10000.0f * v / (3.3f - v);
  return 1.0f / (1.0f / 298.15f + log(r / 10000.0f) / 3950.0f) - 273.15f;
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
      case LIGHT_ALARM:  c = blink ? strip.Color(170, 0, 0) : 0; break;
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
  Wire.setClock(400000);
  link.begin();

  pinMode(NTC_BAT_PIN, INPUT);
  pinMode(NTC_MOTOR_PIN, INPUT);
  pinMode(NTC_CTRL_PIN, INPUT);
  pinMode(NTC_SPARE_PIN, INPUT);
  pinMode(BRAKE_SW_PIN, INPUT_PULLUP);
  pinMode(BRAKE_OUT_PIN, OUTPUT);
  pinMode(HORN_OUT_PIN, OUTPUT);
  digitalWrite(BRAKE_OUT_PIN, LOW);
  digitalWrite(HORN_OUT_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onHall, RISING);

  strip.begin();
  strip.setBrightness(60);
  updateLights(millis());

  if (!ina.begin(INA226_ADDR, &Wire)) Serial.println("! INA226 not found");
  else {
    ina.setShunt(0.001f, 100.0f);   // 1 mOhm shunt on LOW side
    socPct = socFromVoltage(ina.getBusVoltage());
  }
  if (!lsm.begin()) Serial.println("! LSM6DS3 not found");

  Serial.println("VCU ready");
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastLoop = now;
  float dt = (now - lastLoop) / 1000.0f;
  lastLoop = now;
  if (dt > 1.0f) dt = 1.0f;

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

  // FAIL SAFE: link lost -> legal static lights, alarm off.
  // Brake light still follows the physical switch.
  if (!peerAlive()) { lightMode = LIGHT_STATIC; alarmArmed = 0; }

  brakeNow = (digitalRead(BRAKE_SW_PIN) == LOW);
  float volt = ina.getBusVoltage();
  float current = ina.getCurrent() / 1000.0f;
  float tBat = readNtc(NTC_BAT_PIN);
  float tMotor = readNtc(NTC_MOTOR_PIN);
  float tCtrl = readNtc(NTC_CTRL_PIN);

  sensors_event_t accel, gyro;
  lsm.getEvent(&accel, &gyro, nullptr, nullptr);
  leanDeg = atan2(accel.acceleration.x, accel.acceleration.z) * 180.0f / PI;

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

  digitalWrite(BRAKE_OUT_PIN, brakeNow ? HIGH : LOW);
  bool motion = fabs(accel.acceleration.x) > 1.5f ||
                fabs(accel.acceleration.y) > 1.5f;
  digitalWrite(HORN_OUT_PIN, (alarmArmed && motion) ? HIGH : LOW);
  updateLights(now);

  uint16_t faults = 0;
  if (tBat > 60 || tMotor > 100 || tCtrl > 90) faults |= 1 << 0;
  if (volt < PACK_EMPTY_V) faults |= 1 << 1;
  if (!peerAlive()) faults |= 1 << 2;

  tel.seq = txSeq++;
  tel.speed = speedKmh; tel.volt = volt; tel.current = current;
  tel.soc = socPct; tel.tBat = tBat; tel.tMotor = tMotor; tel.tCtrl = tCtrl;
  tel.lean = leanDeg; tel.gear = gear; tel.brake = brakeNow ? 1 : 0;
  tel.light = lightMode; tel.alarm = alarmArmed; tel.faults = faults;

  static uint32_t tTel = 0;
  if (now - tTel >= TELEMETRY_INTERVAL_MS) {
    tTel = now;
    link.send("TEL", encodeTelemetry(tel));
  }
  static uint32_t tHb = 0;
  if (now - tHb >= HEARTBEAT_INTERVAL_MS) { tHb = now; sendHeartbeat(); }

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
