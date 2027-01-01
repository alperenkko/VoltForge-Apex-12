# VoltForge Apex 12 — PCB setup guide (v1)

Three 4-layer boards, each under 100×100 mm. Design goal: a **carrier board for
DevKitC-1 devboards and plug-in modules**, not a custom MCU design. Keep the high
current OFF the PCB.

## 0. The most important rule

**The 72 V pack current never enters the PCB.** The pack goes to the contactor,
fuse and motor controller with 10 AWG cables. The PCB only sees:
- 12 V (lights, horn/alarm control, relay coils)
- 5 V (ESP32 boards, WS2812B)
- 3.3 V (sensors, NFC, screens)

Use **relay modules or external MOSFET modules** for the horn and contactor coil.
The PCB then only drives relay coils (<100 mA) — tiny traces, no heating, no
creepage worry. Do not put a 10 A horn on a 1 oz board trace.

## 1. Board thickness and stack-up

| Setting | Value | Why |
|---|---|---|
| Thickness | **1.6 mm** | Standard, stiff enough for headers and terminals. 2.0 mm only if you have heavy screw terminals. |
| Copper | 1 oz outer / 1 oz inner | Standard. Consider 2 oz outer on board B2 if it carries LED current. |
| Stack-up | Top signal / Inner1 GND / Inner2 PWR / Bottom signal | Continuous ground plane under every signal. |
| Min trace | 0.25 mm (10 mil) | Fine for hand-solderable parts. |
| Clearance | 0.5 mm default, 1 mm for 12 V nets | No 72 V on the board, so 0.5 mm is fine for logic. |
| Via | 0.6 mm drill / 1.2 mm pad | Standard, cheap, hand-solderable. |

## 2. The three boards

| Board | Role | Main parts |
|---|---|---|
| **A — Handlebar** | Display + input | ESP32 #1, 2× 2" SPI TFT, PN532 NFC, buttons, buzzer, 4-pin UART connector |
| **B1 — VCU logic** | Sensing | ESP32 #2, INA226, NTC ×4, voltage divider, hall input, 2×8 inter-board header |
| **B2 — VCU outputs** | Driving | relay/MOSFET drivers, 74HCT541 level shifter, WS2812B output, screw terminals |

B1 and B2 join with a **2×8 pin header (2.54 mm)** carrying:
`+5V, +5V, GND, GND, SDA, SCL, UART_TX, UART_RX, HALL, BRAKE_SW, NTC_BAT, NTC_MOT, NTC_CTRL, VOLT_SENSE, LED_DATA, SPARE`.
Key the connector (missing pin or square pad) so it can't be reversed.

## 3. Trace width (IPC-2221, 1 oz copper, outer layer, 10 °C rise)

| Current | Width (1 oz) | Width (2 oz) |
|---:|---:|---:|
| 0.5 A | 0.2 mm | 0.15 mm |
| 1 A | 0.3 mm | 0.2 mm |
| 2 A | 0.8 mm | 0.5 mm |
| 3 A | 1.35 mm | 0.9 mm |
| 5 A | 2.7 mm | 1.8 mm |
| 10 A | 7.0 mm | 4.5 mm |

Internal layers need roughly **2×** the width — keep power on the outer layers or
use a plane. Add 0.5 mm extra clearance around any trace over 2 A.

## 4. Per-component setup

### Board A — handlebar

| Component | Notes |
|---|---|
| ESP32-S3 DevKitC-1 | 2×19 female headers. **Antenna keepout:** no copper or components within ~15 mm of the antenna end and below the antenna area on all layers. USB port at board edge. |
| 2" SPI TFT ×2 | Both share SCK/MOSI/MISO; separate CS pins. Add 100 nF decoupling at each LCD's VCC. Keep displays at board edges for viewing. |
| PN532 | I2C (SDA/SCL), IRQ, RST. Power from 3V3. Place near board edge for card reading; keep metal parts away. |
| Buttons ×3 | INPUT_PULLUP to GND. No external resistors needed. |
| Buzzer | Drive via NPN transistor + 1k base resistor; flyback diode if inductive. |
| UART connector | 4-pin: TX, RX, GND, +5V. Key it. |

### Board B1 — VCU logic

| Component | Notes |
|---|---|
| ESP32-S3 DevKitC-1 | Same antenna keepout. Place away from MOSFET/relay area on B2. |
| INA226 | I2C, 4k7 pull-ups to 3V3. VIN+ / VIN- route as a **closely spaced differential pair** from the shunt connector — no vias if possible. |
| Shunt (500 µΩ) | Stays on the external GND cable, **not on the PCB**. Bring only its two sense wires to the INA226 via a 2-pin header. |
| NTC ×4 | 10k reference resistor to 3V3 per channel, 100 nF to GND for filtering. ADC1 pins only (GPIO 1/4/6/7). |
| Voltage divider | 100k (1 W) from PACK+ to ADC, 3.3k 1% to GND, 100 nF across the 3.3k. This connects **after the contactor**. 0.5 mm clearance minimum. |
| Hall input | 3V3 pull-up 10k, 100 nF to GND, Schmitt trigger optional. |

### Board B2 — VCU outputs

| Component | Notes |
|---|---|
| Relay modules | **External** — PCB only drives the relay coil via a small NPN MOSFET (IRLZ44N) + 1N4007 flyback. Coil traces 0.5 mm is plenty. |
| 74HCT541 | VCC = 5 V, input from ESP32 3.3 V (HCT tolerates it). Output to WS2815/2812B data with 330 Ω series at the strip. |
| WS2812B output | Power comes from the 5 V buck module, not the PCB. Use a screw terminal or XT60 for 5 V/GND; data trace 0.3 mm. |
| Screw terminals | 12 V in, horn, brake light, signal light. Keep 1 mm clearance between 12 V terminals. |
| Inter-board header | 2×8, keyed, as listed above. |

## 5. Fabrication options

| Option | Recommendation |
|---|---|
| ** solder mask colour** | **Green** — cheapest, fastest, easiest to inspect for solder bridges. Black/white look nice but hide bridges and some fabs charge extra. Use green for v1; colour is cosmetic only. |
| Surface finish | **HASL** (hot air solder leveling) — cheap and fine for hand soldering 0805/1210/TO-220. ENIG only needed for very fine-pitch SMD; not required here. |
| Copper weight | 1 oz standard. 2 oz outer only on B2 if you insist on carrying LED current on-board. |
| Board thickness | 1.6 mm. |
| Layers | 4. Honestly 2 layers would work for these carrier boards, but 4 gives you solid GND/PWR planes for $30/5 — fine. |
| Panelization | Not needed at 100×100 mm. |

Note: "solder colour" usually means **solder mask** colour (the board coating).
Actual solder paste colour doesn't affect price.

## 6. Before you click order

- [ ] Antenna keepout on both ESP32 positions, all layers
- [ ] All connectors keyed / square pad on pin 1
- [ ] 100 nF at every IC VCC pin, closest possible
- [ ] INA226 sense pair routed together, short, no vias
- [ ] No 72 V net anywhere on the PCB
- [ ] Trace widths per the table above
- [ ] Ground plane continuous, no splits under signals
- [ ] Mounting holes M3 (3.2 mm) with 6 mm keepout
- [ ] Silkscreen labels for every connector pin
- [ ] Board outline < 100×100 mm
- [ ] Gerbers generated from KiCad/EasyEDA and previewed before upload

## 7. After the boards arrive

1. Solder one board at a time; start with power rails only and check for shorts with a multimeter (do not connect the pack yet).
2. Add the ESP32 in a socket first, power from USB, confirm it boots.
3. Add modules one at a time.
4. Use `LINK_TEST_ONLY 1` in the firmware to verify A ↔ B1 before adding B2.
5. Bench test with the wheel off the ground.
