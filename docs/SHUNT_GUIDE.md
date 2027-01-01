# Connecting the 3920 shunt (BVS-M-R0005, 500 µΩ, 9 W)

## What the part is

"3920" is the package size: **3.9 mm × 2.0 mm** surface-mount resistor.
It has **two terminals**: one on each short end. It is a plain two-terminal resistor —
no polarity, no +/− marking, no third pin.

```
   ┌──────────────┐
   │              │
───┤   3920 body  ├───
 A │  500µΩ 1%    │ B
───┤              ├───
   └──────────────┘
   A and B are interchangeable electrically.
```

⚠️ The marking "500u Ohms ±1% 9W" is on the part; there is no stripe. If the
resistance looks like a short (0.0005 Ω), that is correct — a normal multimeter
cannot measure it. Use the INA226 or a 4-wire milliohm meter.

## What it does

It sits in the **battery negative (GND) return path**. All load current flows
through it. At 40 A it develops only:

```
V = I × R = 40 × 0.0005 = 20 mV
```

The INA226 measures this tiny voltage and converts it back to current.

## The two separate connections — do not mix them up

The shunt has **two kinds of connection**:

### 1. High-current path (the big copper)

```text
PACK −  ──[ 8 AWG ]──  SHUNT terminal A  ──[ 8 AWG ]──  QS8 − → controller − / all loads
```

These carry the full motor current. Use 8 AWG cable and crimp/bolt the ends — do
not rely on a tiny SMD pad to carry 40 A by itself.

### 2. Sense wires (thin signal wire to INA226)

```text
SHUNT terminal A (battery side)  ──[thin 22AWG]──► INA226 VIN−
SHUNT terminal B (load side)     ──[thin 22AWG]──► INA226 VIN+
```

These carry almost no current — just a voltage measurement.

⚠️ **Which side is VIN+?** The load side (after the shunt) is slightly more
positive than the battery side because current flows from the load back toward
the battery negative. So:
- Load-side pad → **VIN+**
- Battery-side pad → **VIN−**

If the reading is negative in firmware, swap them — no damage.

### Kelvin connection (important)

Connect the sense wires **at the shunt pads**, not at the cable lugs. Run them as
a closely spaced pair to the INA226. If you attach sense wires to the bolt/lug
instead, you measure the voltage drop in the bolt and get wrong readings.

```
             sense wires (thin pair)
              ┌─────────────┐
              │             │
PACK- ──[A]══[SHUNT]══[B]──── load-
          │             │
          └── VIN−  VIN+ ──┘  -> INA226
```

## Mechanical mounting — the real challenge

A 3920 SMD part is too small to solder 8 AWG wire to directly. Use one of these:

### Option A — shunt on a small adapter board (recommended)
Buy a "3920 shunt breakout / current sense board" or make a tiny PCB with:
- two large copper pads/screw terminals for the 8 AWG current path
- two small header pins for the Kelvin sense wires

Solder the shunt onto the pads with plenty of solder (it is 9 W — it gets warm).
Mount the board on a heatsink or metal surface if possible.

### Option B — solder copper tabs to the shunt ends
Solder a small copper strip/brass tab to each end of the shunt, then bolt the 8 AWG
ring terminals onto the tabs. Solder the thin sense wires directly to the same tabs
(or better, right at the shunt end). Keep the tabs short and wide.

### Option C — use a ready-made shunt module
Many sellers offer "500µΩ shunt resistor with terminals" on a small board — easier
and safer than hand-soldering a 3920. If you can find one, use it.

## After wiring — firmware

The firmware already expects this:

```cpp
#define SHUNT_OHMS 0.0005f   // 500 µΩ
ina.setShunt(SHUNT_OHMS, 100.0f);
```

No change needed. At 43 A the shunt dissipates `43² × 0.0005 = 0.92 W` — well
within its 9 W rating.

## Checklist

- [ ] Shunt is in the battery GND return, **in series** (not on the + side)
- [ ] 8 AWG current path uses large pads/tabs, not bare SMD ends
- [ ] Sense wires attach at the shunt pads (Kelvin), as a short pair
- [ ] Load-side pad → VIN+, battery-side pad → VIN− (swap in firmware if reversed)
- [ ] INA226 GND tied to load ground (same as ESP32)
- [ ] INA226 Vbus **not** connected to the 72 V pack
- [ ] Firmware uses `setShunt(0.0005, 100.0)`
