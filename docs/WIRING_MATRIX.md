# VoltForge Apex 12 — final wiring matrix

Two boards: **A** = handlebar, **VCU** = body. Three PCB designs are ordered (5 each):
A, VCU, and a spare/prototype VCU variant. Both boards use the same 3.3V/5V rules.

## 1. A ↔ VCU — 8-core 24AWG spiral cable (3.7m, Robotistan)

| Wire | Signal | Board A pin | VCU pin |
|---|---|---|---|
| 1 | +12V | → LM2596 #2 | from 12V rail (after fuse) |
| 2 | +12V | (parallel with 1) | (parallel) |
| 3 | GND | GND | GND |
| 4 | GND | (parallel with 3) | (parallel) |
| 5 | UART_TX | GPIO 17 | GPIO 18 (RX) |
| 6 | UART_RX | GPIO 18 | GPIO 17 (TX) |
| 7 | KEY_STATE | key switch output (GPIO 24 read) | — (display only) |
| 8 | SPARE | — | — |

115200 baud, XOR checksummed `VF,...` frames. No level shifter (both 3.3V logic).
Doubled power/ground keeps the ~1A handlebar load drop to ~0.1V.

## 2. Board A — handlebar

| Module | Pins | Power | Notes |
|---|---|---|---|
| ESP32-S3 #1 | UART 17/18; I2C 8/9; buttons 6/7/20; buzzer 21; KEY_STATE 24 | 5V from LM2596 #2 → onboard 3.3V LDO | 15mm antenna keepout |
| ST7789VW #1 | CS 10, RE 15, DC 14, SDA 11, SCL 12 | **3.3V from AMS1117** | 240x320, backlight tied to VCC |
| ST7789VW #2 | CS 22, RE 47, DC 23, SDA 11, SCL 12 | **3.3V from AMS1117** | Shared SDA/SCL, own CS/RE/DC |
| PN532 NFC | I2C SDA 8, SCL 9, IRQ 4, RST 5 | 5V (module's own regulator) | Keep metal away from antenna |
| Buttons ×3 | 6 / 7 / 20 → GND | — | INPUT_PULLUP |
| Buzzer | 21 → NPN + 1k | 5V | — |
| LM2596 #2 | 12V in (cable wires 1/2) → 5V out | — | Set 5.00V with multimeter first |
| AMS1117-3.3 | VIN = 5V, VOUT = 3.3V | 10µF in + 10µF out | Powers both screens only |

## 3. VCU board — body

| Module | Pins | Power | Notes |
|---|---|---|---|
| ESP32-S3 #2 | UART 17/18; I2C 8/9; IGNITION 46 | 5V from LM2596 #1 → onboard 3.3V LDO | Same antenna keepout |
| INA226 | I2C; VIN+/− from shunt | 3.3V (tiny current) | Vbus NOT connected to 72V |
| LSM6DS3 | I2C 0x6B | 3.3V | Mount away from switching parts |
| NTC ×4 | ADC 1 / 4 / 6 / 7 | 10k ref to 3.3V + 100nF | ADC1 pins only |
| Voltage divider | 100k → 10k series → GPIO 5 → 3.3k → GND | — | 3.0V Zener at ADC; 100nF at pin; ratio 34.3 |
| Hall | GPIO 42, 10k pull-up | 3.3V | Twisted pair |
| Brake switch | GPIO 43 INPUT_PULLUP | — | Also direct to controller |
| IRLZ44N ×4 | Horn, brake light, signal light, ignition relay | 12V loads | Gates via 74HCT541 at 5V, 1k + 10k pulldown, 1N4007 on coils |
| 74HCT541 | VCC 5V, inputs from 3.3V GPIO | 5V | Level shift for LED data + gates |
| WS2812B | Data via 330Ω; 5V + GND from buck | 5V (1000µF at strip) | Do not low-side switch; leave on, turn off in firmware |
| LM2596 #1 | 12V in → 5V out | — | Powers VCU logic + 74HCT541 |

## 4. Series ignition (key AND NFC)

```text
12V ──[ KEY SWITCH ]──[ RELAY contacts (NO) ]──► motor controller ignition input
                            ▲
                            │ coil
                      IRLZ44N drain (GPIO 46 via 1k, 10k pulldown, 1N4007 across coil)
```

- Key switch is physical and direct — no firmware in the path.
- NFC is read on Board A; result sent over UART; VCU energises the relay only when
  **unlocked AND link alive**. Relay open at boot → card tap required.
- Key alone → dead. NFC alone → dead. Both → runs. NFC lock → cuts ignition.

## 5. Main power / disconnect

```text
PACK+ ──[100A fuse]──► QS8 ──► controller + ZEBBNA CDC-7212-30 (30–100V → 12V 30A)
PACK− ──[500µΩ shunt]──► QS8 ──► controller − / all loads

ZEBBNA 12V 30A ──┬──► 80W headlights (6.7A)
                 ├──► horn (3.3A), signal + brake/stop lights (4A)
                 ├──[LM2596 #1]──► VCU 5V (~1A)
                 ├──[LM2596 #2]── via 8-core cable ──► Handlebar 5V ──► AMS1117-3.3 → screens
                 └──[10A fuse]──┬──[XL4015 #1]──► WS2812B strip 1 (1m, 3.6A @5V)
                                └──[XL4015 #2]──► WS2812B strip 2 (1m, 3.6A @5V)
```

Estimated total 12V load: **~19.3A** vs 30A rating → 36% headroom.
Precharge: close 25W 1kΩ resistor branch → wait ~2.4s → plug QS8 (no arc).
The shunt sense wires go from its pads to INA226 VIN−/VIN+ (Kelvin). See `SHUNT_GUIDE.md`.

## 6. 2×10 headers on the PCBs (when used)

If you populate the optional board-to-board header instead of the cable:

| Female L-KLS1-208-2-20-R (board) | Male DS1022-2X10RF12-B (board) |
|---|---|
| +5V ×2, GND ×2, SDA, SCL, TX, RX, HALL, BRAKE, NTC×3, VOLT, LED_DATA, KEY, NFC, SPARE ×3 | same |

Pin 1 square. Right-angle, 2.54mm, 2×10.

## 7. Bring-up order

1. Multimeter-check 5V and 3.3V rails with no ESP32 fitted.
2. Fit ESP32 on VCU, power by USB, confirm boot and I2C scan (0x44 INA, 0x6B LSM).
3. Verify pack voltage divider reads ~2.8V at full charge.
4. Verify INA current reads ~0A with no load.
5. Connect A ↔ VCU 8-core; run `LINK_TEST_ONLY 1`.
6. Add screens; confirm both ST7789s boot.
7. Test NFC tap → ignition relay closes; NFC lock → opens.
8. Bench with wheel off ground; only then connect 12V loads.
