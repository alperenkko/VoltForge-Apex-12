# VoltForge Apex 12 — test firmware

**Bench test firmware only.** Two ESP32-S3-N16R8 boards talking over UART.

| Board | Role | What it has |
|---|---|---|
| A — `display` | Handlebar unit | PN532 NFC, **two** 2" ST7789VW TFTs, gear/light buttons, key-state input |
| B — `vcu` | Main body | Brake switch, NTC, INA226, hall speed, LSM6DS3 IMU, WS2812B strip |

Libraries: Adafruit GFX, Adafruit ST7735 and ST7789 Library, Adafruit PN532, Adafruit INA226, Adafruit LSM6DS, Adafruit Unified Sensor, Adafruit NeoPixel.

Power: LM2596 12V→5V module on each board; AMS1117-3.3 + 10µF in/out on Board A for the two screens.
Power: a ready-made 12 V → 5 V buck module feeds both ESP32 boards and the WS2812B strip.

## ⚠️ Read this before powering anything

1. **Throttle and the physical brake stay hardwired to the commercial controller.** The ESP32s never generate throttle or brake commands. `BRAKE_OUT_PIN` drives the **brake light**, not the motor brake.
2. **NFC must cut the controller's ignition / a DC contactor**, not just a GPIO. This firmware only sends an `alarmArmed` flag — it does not immobilize anything by itself.
3. **Raw UART over 2.5 m is noise-sensitive.** For the real build use CAN (SN65HVD230) or RS485, twisted pair, common ground, and TVS protection.
4. **Do not ride on this firmware.** It is for proving sensors, wiring, and the link on a bench with the wheel off the ground.
5. All pins in `lib/vf_protocol/src/config.h` are **guesses**. Verify against your wiring.

## Wiring (start here)

### UART link — cross TX/RX, share GND

| Display unit (A) | VCU (B) |
|---|---|
| GPIO 17 (TX) | GPIO 18 (RX) |
| GPIO 18 (RX) | GPIO 17 (TX) |
| GND | GND |

Both boards also connect to USB for serial monitoring. UART0 (USB) stays free for debug.

### Shared I2C (on each board)

| Signal | GPIO |
|---|---|
| SDA | 8 |
| SCL | 9 |

### Display unit (A)

| Device | Pins |
|---|---|
| ST7789VW #1 | CS 10, RE(RST) 15, DC 14, SDA(MOSI) 11, SCL 12, VCC=3.3V |
| ST7789VW #2 | CS 22, RE 47, DC 23 — shares SDA 11 / SCL 12, VCC=3.3V |
| PN532 | I2C, IRQ 4, RST 5 |
| Buttons | UP 6, DOWN 7, MODE 20 (INPUT_PULLUP → GND) |
| Buzzer | 21 |

> Both displays are ST7789VW (240×320) on the same SPI bus (SDA 11, SCL 12), with separate CS/RE/DC pins. VCC comes from AMS1117-3.3. Change `TFT2_*` / `TFT1_*` in `config.h` if needed.

### VCU (B)

| Device | Pins |
|---|---|
| WS2812B strip (5 V) | GPIO 2 via 74HCT541 level shifter + 330 Ω |
| NTC battery / motor / controller / spare | ADC GPIO 1 / 4 / 6 / 7 (S3 ADC1 pins only) |
| Voltage divider | GPIO 5 — 100k + 10k series + 3.3k, ×34.3 in firmware, 3.0V Zener clamp |
| INA226 | I2C 0x44 — **500 µΩ shunt in battery GND return** (see `docs/CIRCUIT.md`) |
| IMU | LSM6DS3 — I2C 0x6B (scan first; 0x6A also common) |
| Hall speed | GPIO 42, interrupt on RISING |
| Brake switch | GPIO 43, INPUT_PULLUP (switch to GND) |
| Brake **light** output | GPIO 44 |
| Horn output | GPIO 45 |

## Calibration (config.h)

| Constant | Meaning |
|---|---|
| `PULSES_PER_WHEEL_REV` | Hall pulses per wheel turn. Spin the wheel 10×, count pulses, divide by 10. **This is why speed will be wrong until calibrated.** |
| `WHEEL_CIRCUMFERENCE_M` | 0.96 m for a 12" wheel |
| `BATTERY_CAPACITY_AH` | 30 (matches your BOM) |
| `PACK_FULL_V` / `PACK_EMPTY_V` | 87.6 / 67.2 for 24S LiFePO4 |

## Build and flash

```bash
cd firmware
pio run -e display -t upload   # board A (plug in USB, note COM port)
pio run -e vcu     -t upload   # board B
pio device monitor             # watch debug output
```

If PlatformIO picks the wrong COM port, add `upload_port = COMx` under the matching env in `platformio.ini`.

## Test sequence

1. **Link test first.** Set `#define LINK_TEST_ONLY 1` in `config.h`, flash both boards, open two serial monitors. You should see `PING` on one and `got PING` on the other. If you see `LINK LOST`, swap TX/RX or check GND.
2. **Set it back to 0**, flash both.
3. Watch the VCU serial monitor: speed, volts, amps, SOC, `link=OK`.
4. Press buttons on the display; watch `CMD` values change the gear/light readout.
5. Tap an NFC card; VCU should print `AUTH accepted`.
6. Spin the wheel by hand; speed should rise. Calibrate `PULSES_PER_WHEEL_REV`.
7. Pull the UART cable: display shows `VCU LINK LOST`, VCU falls back to static legal lights and disarms the alarm, while the brake light still follows the physical switch. **This is the fail-safe you are testing.**

## Protocol (for debugging)

```
VF,TEL,12,3.2,76.8,-41.5,88,31,44,39,2.1,3,0,1,0,0*XX
VF,CMD,3,1,0,0*XX
VF,AUTH,04:A3:2F:1B,1*XX
VF,HB,42*XX
```

`XX` is the XOR of everything between `VF,` and `*`. A wrong checksum frame is silently dropped.

## Known limitations (intentionally left for v2)

- No CAN/RS485 yet — raw UART only
- Speed uses hall pulses, not the controller's own speed signal
- SOC is coulomb counting + a voltage lookup; it needs a full charge to re-zero
- No watchdog timer on the ESP32 itself (only the link heartbeat)
- Light patterns are a demo, not road-legal light programming
- Gear is a reported state only; it does **not** drive the motor
