#pragma once

// ------------------------------------------------------------------
// VoltForge Apex 12 - shared pin map / calibration
// ALL PINS ARE GUESSES. Verify against your actual wiring before power.
// ESP32-S3-N16R8: avoid GPIO 26-32 (used by octal PSRAM/flash).
// ------------------------------------------------------------------

// ---- UART link between the two boards -----------------------------
#define LINK_BAUD          115200
#define LINK_TX_PIN        17
#define LINK_RX_PIN        18

// ---- Shared I2C bus ------------------------------------------------
#define I2C_SDA_PIN        8
#define I2C_SCL_PIN        9
#define I2C_FREQ           400000

// ---- DISPLAY UNIT (board A) ---------------------------------------
// 2" ST7789VW SPI screen: pins CS RE DC SDA SCL VCC GND
#define TFT2_CS_PIN        10
#define TFT2_DC_PIN        14
#define TFT2_MOSI_PIN      11   // SDA
#define TFT2_SCK_PIN       12   // SCL
#define TFT2_RST_PIN       15   // RE

// Second ST7789VW (shares SDA/SCL, own CS/RE/DC)
#define TFT1_CS_PIN        22
#define TFT1_DC_PIN        23
#define TFT1_RST_PIN       47   // RE
#define KEY_STATE_PIN      24   // handlebar key state (display only)

#define IGNITION_PIN       46   // IRLZ44N -> relay in series with key switch

// PN532 NFC (I2C mode)
#define PN532_IRQ_PIN      4
#define PN532_RST_PIN      5

// Gear / mode buttons (active LOW with INPUT_PULLUP)
#define BTN_UP_PIN         6
#define BTN_DOWN_PIN       7
#define BTN_MODE_PIN       20
#define BUZZER_PIN         21

// ---- VCU (board B) -------------------------------------------------
#define LED_PIN            2
#define NUM_LEDS           60

// NTC 10k voltage dividers
// ADC1 pins on ESP32-S3 are GPIO 1..10 only. GPIO 39-41 are NOT ADC.
#define NTC_BAT_PIN        1
#define NTC_MOTOR_PIN      4
#define NTC_CTRL_PIN       6
#define NTC_SPARE_PIN      7
#define VOLT_SENSE_PIN     5      // 100k/3.3k divider -> ADC, max ~2.8V

#define INA226_ADDR        0x44
#define LSM6DS3_ADDR       0x6B   // scan first; 0x6A also common
#define SHUNT_OHMS         0.0005f // BVS-M-R0005: 500 uOhm external shunt in GND return
#define SHUNT_MAX_A        100.0f
#define DIVIDER_RATIO      34.3f   // (100k + 10k series + 3.3k) / 3.3k

#define HALL_PIN           42
#define BRAKE_SW_PIN       43     // physical brake switch, INPUT_PULLUP
#define BRAKE_OUT_PIN      44     // brake LIGHT only - never the motor brake
#define HORN_OUT_PIN       45

// ---- Calibration ---------------------------------------------------
#define WHEEL_CIRCUMFERENCE_M  0.96f   // 12" wheel
#define PULSES_PER_WHEEL_REV   60.0f   // CALIBRATE: hall pulses per wheel turn
#define BATTERY_CAPACITY_AH    30.0f
#define PACK_FULL_V            87.6f   // 24S LiFePO4
#define PACK_EMPTY_V           67.2f

// ---- Timing --------------------------------------------------------
#define TELEMETRY_INTERVAL_MS  100
#define HEARTBEAT_INTERVAL_MS  200
#define LINK_TIMEOUT_MS        1200

// Set to 1 for the minimal "do the boards talk?" test.
#define LINK_TEST_ONLY         0
