# VoltForge Apex 12 — proposed circuit diagram

**STATUS: DESIGN PROPOSAL, NOT A VALIDATED SCHEMATIC.**
Values are starting points. Verify every part against its datasheet and bench-test
at low voltage before connecting the 72 V pack. Have someone experienced review
the high-current section before you ride anything.

Based on `BOM.csv`, `ARCHITECTURE.md` and `SAFETY.md` as of 2026-12-17.

---

## 1. Power tree

```text
  PACK: 72 V 30 Ah LiFePO4 (24S, 87.6 V full, ~67 V empty)
   |
   |  [BMS - CONFIRM it is inside the bought pack; 24S, >=80 A continuous, LV cutoff]
   |
   +---[ MAIN FUSE 100 A + holder ]---< at the battery connector, not mid-harness
         |
         +---[ KILL SWITCH, NC, handlebar ]---> cuts CONTACTOR COIL only
         |
         +---[ DC CONTACTOR 72 V / 100 A ]--------------------+
         |      ^ coil driven by VCU through logic MOSFET     |
         |      | + flyback diode across coil                 |
         |      |                                            |
         |      +--[ PRECHARGE: 1 kOhm / 5 W resistor + switch ]
         |          parallel across contactor, close FIRST   |
         |                                                   |
         +---> MOTOR CONTROLLER (from the 3 kW kit)           |
         |       THROTTLE -----> DIRECT to controller         |
         |       BRAKE SWITCH -> DIRECT to controller         |
         |       (never through an ESP32)                     |
         |              |                                    |
         |              +--> 3 kW HUB MOTOR U/V/W             |
         |                   + HALL 5V/GND/A/B/C              |
         |                   + 2x TORQUE ARMS on axle         |
         |                                                   |
         +---> 72V -> 12V BUCK (10 A, from BOM) --------------+
                 |  (this rail never turns off - alarm needs it)
                 |
                 +--[ FUSE 10 A ]--> HEADLIGHTS (80 W set)
                 +--[ FUSE 5 A  ]--> HORN (110 dB)
                 +--[ FUSE 3 A  ]--> 5V buck --> WS2812B strip + level shifter
                 +--[ FUSE 3 A  ]--> 12V -> 5V BUCK #1 --> VCU board (ESP32 + sensors)
                 +--[ FUSE 3 A  ]--> 12V -> 5V BUCK #2 --> DISPLAY board (ESP32 + screens)
                                          |
                                          +--> 3V3 (devboard LDO / external for PN532)
```

**Missing from BOM but required by this diagram:** main fuse + holder, DC contactor,
kill switch, precharge resistor + switch, 2× 5 V buck, 3× 12 V fuses, flyback diode,
logic MOSFET for the coil, TVS across the 72 V rail, bulk capacitor, XT90 connectors,
wire, torque arms, level shifter. See the "BOM additions" section in the chat reply.

---

## 2. HIGH-CURRENT loop (the part that can kill you)

```text
   PACK+ o----[100A FUSE]----o----[CONTACTOR]----o----> CONTROLLER +    (+72 V)
                                   ^  ^
                                   |  +--[1k/5W PRECHARGE]--+
                                   |     (close before contactor)
                                   |
                              COIL (2 wires)
                              D1 flyback across coil
                              Q1 logic N-MOSFET: G<-VCU, S<-GND, D<-coil-
                                                    |
   PACK- o----[ SHUNT 0.5 mOhm / 20 W ]----o----> CONTROLLER -    (GROUND RETURN)
                ^                         ^
                |                         |
             INA226 VIN-                INA226 VIN+
             (battery side)             (load side)

   TVS 1.5KE82A across PACK+ / PACK- after the fuse (transient clamp).
   Bulk cap 470 uF / 100 V across the 72 V rail near the controller.
```

**Why the shunt is on the GND side:** your `SAFETY.md` already says this, because
putting the INA226 on the high side would expose it to 72 V. Correct instinct.
But it creates the problem in section 3.

---

## 3. INA226 low-side current sensing (BUILD DECISION 2026-12-17)

Confirmed approach: **remove the INA226 breakout's onboard shunt resistor**, put
the external 500 µΩ shunt **in series with the battery GND return**, and wire the
INA226 inputs **in parallel across that shunt**. This is the correct topology.

```text
   PACK- o----[ BVS-M-R0005  500 uOhm / 9W / 1% ]----o----> all loads (LOAD_GND)
                    ^                              ^
                    |                              |
                INA226 VIN-                    INA226 VIN+
             (battery side)                    (load side)

   INA226 GND  ----> LOAD_GND (same ground as ESP32)  <- recommended
   INA226 SDA/SCL --> VCU I2C (4.7k pull-ups to 3V3)
   INA226 VDD     --> 3V3 or 5V (match breakout)
```

Optional: connect `INA226 GND` to `PACK-` instead. Both give the same differential
reading; tying GND to LOAD_GND keeps I2C levels referenced to the ESP32 ground.

Numbers with the 500 µΩ shunt:
- 42 A (3 kW / 72 V) -> 21 mV across shunt
- 100 A peak -> 50 mV -> 5 W dissipated (shunt is rated 9 W, OK)
- INA226 shunt voltage range is ±81 mV, so ~160 A is the absolute ceiling.
- Calibration: `ina.setShunt(0.0005f, 100.0f)` in the Adafruit library.

Use a **Kelvin (4-wire) sense**: run separate thin pairs from the two shunt pads
straight to VIN+ and VIN-, not through the high-current terminal bolts.

### STILL UNSOLVED: measuring pack voltage

The INA226 **Vbus pin is rated 36 V max**; the pack reaches 87.6 V. Do not connect
it directly. Two options with parts already in your cart:

```text
 Option A (for INA226 Vbus, 0..36 V):
   PACK+ --[100k 1W]--+--[10k]-- LOAD_GND
                      +--> INA226 VBUS  (87.6 V -> ~8 V)
                           firmware: Vpack = reading * 11.0

 Option B (for ESP32 ADC, 0..3.3 V) — SAFER:
   PACK+ --[100k 1W]--+--[3.3k 1%]-- LOAD_GND
                      +--> ESP32 ADC   (87.6 V -> ~2.80 V)
                           firmware: Vpack = reading * (103.3/3.3) = reading * 31.3
```

⚠️ A 100k/10k divider gives ~8 V, which **will destroy an ESP32 ADC input**. Use
3.3k as the low leg if the signal goes to the ESP32, not 10k.

⚠️ **Firmware fix still needed:** the `.ino` uses `ina.getBusVoltage()` as pack
voltage. Either multiply by 11 (Option A) or replace it with the ADC reading and
multiply by 31.3 (Option B). Do not leave it as-is.

---

## 4. Sensor wiring (VCU board B)

```text
 NTC (battery / motor / controller / spare), one channel each:

   3V3 ----[ 10k 1% ]----o----> ADC pin (GPIO 1 / 39 / 40 / 41)
                         |
                        NTC 10k
                         |
                        GND

 HALL speed (open collector, from motor or separate sensor):

   3V3 ----[ 10k pull-up ]----o----> GPIO 42 (interrupt, RISING)
                              |
                          HALL output
                              |
                             GND

 BRAKE switch:

   GPIO 43 (INPUT_PULLUP) ----o----[ switch ]----o GND
   (the same physical switch also goes DIRECT to the controller)

 WS2812B (5 V — replaces WS2815 as of 2026-12-17):

   GPIO 2 --[ 74HCT541 level shifter 3V3->5V ]--> DIN
   5 V -----> strip V+       GND -----> strip GND
   (330 ohm in series with DIN, 1000 uF across 5 V/GND at the strip)
   IMPORTANT: power the strip from the 12V->5V buck, NOT from 12 V.

 INA226 / LSM6DS3:  shared I2C SDA=8, SCL=9

 CONTACTOR / HORN / BRAKE LIGHT:  via MOSFET or relay module, never straight from GPIO
```

---

## 5. Board-to-board link

```text
   DISPLAY (A)                          VCU (B)
   GPIO17 TX  ------------------------> GPIO18 RX
   GPIO18 RX  <------------------------ GPIO17 TX
   GND        ------------------------- GND
   +5V (opt) -------------------------> +5V (only if one side powers the other)

   4-wire 24 AWG spiral cable. For the real build replace raw UART with
   CAN (SN65HVD230 x2) or RS485 on the same twisted pair + TVS.
```

---

## 6. Handlebar board (A) — signal map

```text
 ESP32-S3 #1
   I2C  SDA=8 SCL=9  --> PN532 NFC (IRQ=4, RST=5)
                     --> 1.8" I2C display @0x3C
   SPI  SCK=12 MOSI=11 MISO=13
        --> 2" TFT: CS=10 DC=14 RST=15 BL=16
   GPIO 6 / 7 / 20  --> gear + light buttons (INPUT_PULLUP to GND)
   GPIO 21          --> buzzer (through NPN transistor, not direct)
```

---

## 7. Failsafe rules (design intent, not yet implemented in hardware)

1. Throttle and brake are **hardwired** to the controller. No software in the path.
2. Link lost > 1.2 s -> lights fall back to static/legal, alarm disarms. Brake light still follows the physical switch.
3. NFC unlock must interrupt the **contactor coil / controller ignition**, not just set a software flag.
4. Precharge before closing the contactor, or the contacts will weld on the first connection.
5. Kill switch cuts the contactor coil, so it works even if the ESP32 is locked up.

---

## 8. Netlist summary

| Net | From | To | Notes |
|---|---|---|---|
| PACK+ | Battery + | Fuse -> Contactor -> Controller, 72->12 V buck | 10 AWG |
| PACK- | Battery - | Controller -, buck -, shunt battery side | 10 AWG |
| LOAD_GND | Shunt load side | All loads, INA226 VIN+ | few mV above PACK- |
| 12V | Buck out | Fused headlight/horn/LED/5 V bucks | 18 AWG |
| 5V_A / 5V_B | 12->5 V bucks | Each ESP32 devboard + peripherals | 3 A each |
| VBUS_SENSE | 100k/10k divider | INA226 Vbus | ×11 in firmware |
| SDA/SCL | ESP32 | INA226, LSM6DS3, PN532, 1.8" display | 4k7 pull-ups |
| TFT_SPI | ESP32 | 2" TFT | CS/DC/RST/BL + SPI |
| UART_A/B | ESP32 A <-> B | TX/RX/GND | 4-wire cable |
| COIL | VCU MOSFET | Contactor coil + flyback diode | switched low side |
| HALL | Sensor | GPIO 42 | 3V3 pull-up |
| NTC1..4 | Dividers | GPIO 1/39/40/41 | 10k reference |

---

## 9. Özdisan cart — 2026-12-17 (₺2,656.20 / ~$51.72)

Source: `Sepet_17.12.2026_1216.pdf`. These are **raw electronic components**, in
addition to the retail modules in `BOM.csv`.

| # | Part | Qty | Total ₺ | Role / warning |
|---|---|---|---|---|
| 1 | TPS54302DDCR (sync buck, **0.596–28 V in**, 3 A) | 10 | 538.37 | ⚠️ 28 V MAX input. Use **12 V -> 5 V**, never 72 V in. |
| 2 | IRLZ44N (N-MOSFET 47 A **55 V**) | 10 | 611.36 | ⚠️ 55 V < 87.6 V pack. Fine for 12 V low-side switching; **never** in the 72 V main line. |
| 3 | PC817 optocoupler DIP-4 | 20 | 72.92 | Isolate ESP32 from 12 V/72 V sense lines. Good. |
| 4 | CD4066 quad bilateral switch | 10 | 275.11 | Signal routing only. Not for 12 V power. |
| 5 | **BVS-M-R0005 shunt 500 µΩ / 9 W / 1%** | 1 | 73.74 | The external shunt in section 3. Correct part. |
| 6 | 74HCT541 buffer (5 V) | 10 | 270.56 | 3 V3 -> 5 V level shift for WS2812B data. HCT inputs accept 3.3 V at Vcc=5 V. Good. |
| 7 | 1N4007 (1 A / 1000 V) | 10 | 9.98 | Flyback diode across contactor/coil. Good. |
| 8 | 1N5819 Schottky (1 A / 40 V) | 5 | 8.29 | Reverse polarity / buck protection on 12 V only. |
| 9 | 10 kΩ 1/4 W | 20 | 11.76 | NTC dividers, pull-ups, divider low leg for INA Vbus option. |
| 10 | 100 Ω 1/4 W | 10 | 6.23 | MOSFET gate resistors. WS2812B data needs **330 Ω** (not in cart). |
| 11 | 1 kΩ 1/4 W | 20 | 11.41 | Gate resistors, pull-ups. |
| 12 | 3.3 kΩ 1/4 W | 10 | 6.23 | Low leg for the **ESP32-safe 100k/3.3k divider**. |
| 13 | 2.2 kΩ 1% | 10 | 8.64 | Precision divider / filter. |
| 14 | 100 kΩ 1 W | 5 | 8.41 | High leg of voltage divider. |
| 15 | 100 kΩ 3 W | 2 | 6.72 | Not a precharge resistor — you still need **1 kΩ / 5 W**. |
| 16–21 | Pin headers / female headers 32–40 pin | 12 | 141.21 | ESP32 sockets and breakout wiring. |
| 22–23 | 100 nF / 50 V MLCC 1210 | 51 | 248.77 | Decoupling. Use one per IC close to its VDD pin. |
| 24 | 1000 µF **35 V** electrolytic | 20 | 364.16 | ⚠️ 35 V only — **12 V rail only**, never across the 72 V pack. Need 100 V parts for that. |
| 25 | 100 pF / 50 V NP0 | 20 | 23.30 | Filtering / compensation. |

### Three things in this cart that will fry if wired naively

1. **TPS54302 is a 28 V part.** It cannot take 72 V. Feed it from your existing
   72->12 V buck output and use it to make 5 V (or 3.3 V) for the logic boards.
2. **IRLZ44N is rated 55 V.** The charged pack is 87.6 V. Use these only for
   12 V low-side switching (contactor coil, horn, brake light). The main 72 V
   path needs the contactor + fuse, not these MOSFETs.
3. **1000 µF caps are 35 V.** They belong on the 12 V rail. If you want bulk
   capacitance on the 72 V rail, buy 100 V rated parts.

### Still not covered by this cart (must buy separately)

- DC contactor 72 V / 100 A, main fuse 100 A + holder, kill switch
- 1 kΩ / 5 W precharge resistor + switch
- TVS 1.5KE82A, 100 V bulk capacitor
- XT90 connectors, 10 AWG wire, ring terminals
- Brake switches, second display, torque arms, WS2812B level shifting parts
  (the 74HCT541 covers this) and a 330 Ω data resistor
