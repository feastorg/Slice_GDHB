# Gate-Driven H-Bridge (GDHB)

GDHB drives one brushed DC motor from a discrete full bridge: four TI
CSD18512Q5B N-channel MOSFETs switched by an Allegro A4957 gate driver,
with the Nano setting each switch directly. It is for experiments that
need more motor current than a driver IC carries, up to 10 A at 24 V. The
bus E-stop gates every driver input in hardware.

**Board:** S, 70 × 100 mm, 4 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_GDHB/)

## Connections

J2 is a 4-position WAGO 2606-1104 terminal on the right-hand edge. Its
labels are on the back silkscreen; top to bottom:

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 pin 4 | MOTOR+ | bridge output A (SA) |
| J2 pin 3 | PWR IN | VBB, motor supply in, 24 V max |
| J2 pin 2 | MOTOR- | bridge output B (SB) |
| J2 pin 1 | PWR GND | PGND, motor supply return |

There is no reverse-polarity protection: pin 3 is +, pin 1 is −. Fuse the
supply lead outside the board (see Ratings).

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_SNS | E-stop input, LOW = stop |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | LED | WS2812B status LED |
| D6 | BLO1 | A4957 BLO, leg B low side |
| D9 | AHI1 | A4957 AHI, leg A high side (Timer1 OC1A) |
| D10 | ALO1 | A4957 ALO, leg A low side (Timer1 OC1B) |
| D11 | BHI1 | A4957 BHI, leg B high side |
| A0 | FAULT1 | A4957 FAULT, open drain, LOW = fault |
| A1 | RESET1 | A4957 RESET, LOW = sleep |
| A4 / A5 | I2C_DAT / I2C_CLK | bus I2C |

AHI and BHI swapped pins in November 2026 (AHI was on D11, BHI on D9), so
Timer1's two outputs drive both switches of leg A.

## Status

- Built: not yet built. The silkscreen title reads
  `BREAD Slice / Gate-Driven / H-Bridge / SLC_GDHB / G3 r1 12-2026`.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
  The hand parts are A1, C5, C6, C8, C21, D1, J1, J2, Q1-Q4 and U2. For U2 and
  Q1-Q4, put paste on every pad by hand, U2's exposed pad and the FET drain
  tabs included, preheat the board, then use hot air.
- Tested: no bench records yet. The 10 A check is
  [#4](https://github.com/feastorg/Slice_GDHB/issues/4).
- Known issues:
  [#4](https://github.com/feastorg/Slice_GDHB/issues/4) (bench check
  at 10 A),
  [#5](https://github.com/feastorg/Slice_GDHB/issues/5) (firmware),
  [#10](https://github.com/feastorg/Slice_GDHB/issues/10) (core v1
  follow-ups).

## Use

Firmware: none yet ([#5](https://github.com/feastorg/Slice_GDHB/issues/5)).
A sketch must read the e-stop (D2 on a Nano) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

### E-stop

Bus E_STOP (J1 pin 6) reaches a 100k pull-down (R7) through R6 (1k), so an
open, low or unplugged line is a stop. U3 (74LVC1G17) buffers it to
ESTOP_OK, and U4/U5 (SN74LVC2G08) AND each of AHI, ALO, BHI and BLO with
ESTOP_OK before the A4957: a stop holds all four inputs low and every FET
gate off, whatever the Nano does. The Nano reads the buffered line on D2.
JP2 (BENCH, open by default, marked OPEN IN LOAF) pulls the line high
through R8 (10k) for use off the Loaf; leave it open in a Loaf.

### Ratings

| Item | Rating |
| --- | --- |
| Motor current | 10 A continuous |
| VBB (motor supply, J2.3 to J2.1) | 24 V max |
| Logic | 5 V from the slice bus (Nano and A4957 VDD) |

- **Fuse the motor supply.** An inline 15 A fuse in the VBB lead, outside
  the board, is required. The board has no fuse, no current limit or
  current sense, and no reverse-polarity protection; D2 (SMCJ26A) clamps
  VBB transients only (about 35 V at 10 A, under the FETs' 40 V).
- **Use synchronous rectification.** At 10 A a body diode carrying the
  freewheel current dissipates about 4 W. Drive leg A at 20 kHz with
  complementary AHI/ALO (Timer1 OC1A/OC1B) and hold leg B static for
  direction.
- **Ramp the duty cycle (soft start).** The bridge has 440 uF of bulk
  capacitance and no inrush or current limiting.
- **Order 1 oz copper on all four layers** (1.6 mm); the copper is sized
  for 10 A at a 20 C rise on 1 oz.
- PGND (FET sources, bulk caps, J2.1) joins the logic GND only at NT2,
  beside U2.

### Bill of materials

`documentation/BOM_GDHB_v0.ods` and `documentation/BREAD_Slice.csv` predate
this revision (they list the old parts and counts) and are stale. Take the
BOM from the schematic (KiCad: Tools > Generate BOM, or
`kicad-cli sch export bom`); the MPN field carries the part numbers.

### Design notes

- **C9 (VREG) is 10 uF, not 20 x CBOOT after DC bias.** The A4957
  datasheet (A4957-DS Rev. 2, "VREG Capacitor Selection", p. 10) sizes
  the VREG capacitor to limit the VREG drop when a low-side turn-on and
  a bootstrap recharge come together, and calls 20 x CBOOT "a
  reasonable value". With CBOOT = 330 nF (C8, C21) that is 6.6 uF.
  C9 (YAGEO CC1206KKX7R8BB106, 10 uF 25 V X7R 1206; I have no bias curve
  for it) would keep about 3.5 uF at 13 V on KEMET's DC-bias curve for the
  comparable C1206C106K3RACTU
  (-65%), about 2.9 uF at VREG max (13.9 V) and -10% tolerance: 9 to 11 x
  CBOOT (313 nF at 13 V).
  The drop it has to hold is one low-side gate charge plus one
  bootstrap recharge, 2 x 98 nC (CSD18512Q5B Qg max at 10 V): 56 mV
  at 3.5 uF, 68 mV at 2.9 uF, and still only 131 mV at 1.5 uF.
  VREG is 12.65 V minimum and its
  undervoltage lockout trips at 5.85 V maximum (VREGUVOFF, p. 5), so
  the margin is over 6.7 V. Charging both bootstrap capacitors from
  0 V at once out of C9 alone (2 x 330 nF x 12 V) would pull VREG
  down 2.7 V, still about 4 V above the lockout. The regulator's
  average load at 20 kHz with one leg switching (2 x 98 nC x 20 kHz,
  3.9 mA) is inside the 8 mA its 12.65 V minimum is specified at
  (p. 4).
- **NT2 (the only GND-PGND join) sits beside U2, not at the bulk
  capacitor's negative.** The A4957 layout notes (p. 11, first bullet,
  and Figure 2) return GND and the MOSFET sources separately to the
  negative of the motor-supply filter capacitor. Here that would tie
  GND at C5.2 or C6.2, 25-35 mm away through the VBB/PGND planes, and
  carry the low-side gate returns through it: the GLA/GLB gate loops
  would grow from about 24/28 mm2 to 177/529 mm2 (C5.2) or 997/537 mm2
  (C6.2). Beside U2, NT2 lands on the PGND pour that holds cell A's
  ceramic negatives (C16.2 is 6.2 mm away), which keeps those loops
  small. The datasheet calls its layout notes "only recommendations"
  and asks for each design to be tested at maximum current (p. 11):
  check the GND-PGND difference and low-side VGS ringing at 10 A.
