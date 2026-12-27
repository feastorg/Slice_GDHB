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

J2 is a 4-position push-in terminal, Phoenix Contact 1719215 (SPT 5/ 4-H-7,5-ZB), on
the right-hand edge. It stands 19.6 ±0.2 mm above the board, and the case leaves
21.57 mm. Its labels are on both sides of the board; on the front the two supply pins
read `PWR +` and `PWR -`. Top to bottom:

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 pin 4 | MOTOR+ | bridge output A (SA) |
| J2 pin 3 | PWR IN, PWR + | VBB, motor supply in, 24 V max |
| J2 pin 2 | PWR GND, PWR - | PGND, motor supply return |
| J2 pin 1 | MOTOR- | bridge output B (SB) |

The entries are 6.9 mm above the board at their centre and take a wire up to 6.9 mm
over its insulation. The panel's wire slot ends at 7.3 mm, so the case has a notch over
it for these wires, 30.5 mm wide and up to 11.0 mm above the board. CE1 to CE4
(`KMLib_Mechanical:Cable_Exit_W7.0mm`, no pads, not in the BOM or the position files)
mark where the wires of pins 4 to 1 cross the panel.

**To release a wire,** switch the motor supply off, then take the front panel off: the
release slots sit above the notch, behind the panel. The notch is open at the bottom,
so the panel goes back on over the fitted wires.

There is no reverse-polarity protection: pin 3 is +, pin 2 is −. Check it with a
meter, and fuse the + lead at the supply (see Ratings). Connect PWR GND first and
disconnect it last.

**Use a motor supply whose negative is not joined to the Loaf's,** also not by a
laptop on USB. Joined, the bus ground (3 A per pin) carries motor current even with
correct wiring: by calculation 5.5 of 10 A with 1 m of AWG18 as minus lead, 2.5 A with
5 mΩ. Readings on other Slices then shift while the motor runs. If you must join them,
keep that lead short and thick. With PWR GND loose, the bus ground carries all of it.
Swapped wires short the supply through it, and its track can burn before the fuse opens.

**Never plug or unplug J2 with the supply on.** The 440 uF on the board draw about
270 A for a moment in simulation (24 V, 1 uH and 35 mohm of leads and switch). The board
survives it, but the contact arcs. Connect first, then switch the supply on.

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
  Q1-Q4, line up U2's dot with the triangle on the board: it points at pin 1,
  on the side facing C14. Put paste on every pad by hand, U2's exposed pad and the FET drain
  tabs included, preheat the board, then use hot air.
  Trim J2's pins after soldering: they come 3.0 ±0.2 mm through the board, and the
  case has 3.23 mm under it.
- Tested: no bench records yet. Do the [first power-up](docs/testing.md) before you connect a
  motor. The 10 A check is [#4](https://github.com/feastorg/Slice_GDHB/issues/4).
- Known issues:
  [#4](https://github.com/feastorg/Slice_GDHB/issues/4) (bench check
  at 10 A),
  [#5](https://github.com/feastorg/Slice_GDHB/issues/5) (firmware),
  [#10](https://github.com/feastorg/Slice_GDHB/issues/10) (core v1
  follow-ups).

## Use

Firmware: `firmware/` holds a sketch for the bench, not a product
([#5](https://github.com/feastorg/Slice_GDHB/issues/5)). It runs the bridge up to 50 % in both
directions, on single characters from the serial monitor (`x`: everything off), for steps 10 to 15 of
[Testing](docs/testing.md). It has not run on hardware.
Any other sketch must read the e-stop (D2 on a Nano) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at most), so it
stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an unpowered Loaf: do not plug
USB into a Slice there. Unplug it before you switch the Loaf off: other Slices may lack this protection.

### E-stop

Bus E_STOP (J1 pin 6) reaches a 100k pull-down (R7) through R6 (1k), so an
open, low or unplugged line is a stop. U3 (74LVC1G17) buffers it to
ESTOP_OK, and U4/U5 (SN74LVC2G08) AND each of AHI, ALO, BHI and BLO with
ESTOP_OK before the A4957: a stop holds all four inputs low and every FET
gate off, whatever the Nano does. The Nano reads the buffered line on D2.
**The hardware does not remember a stop:** when the line goes high again, the bridge goes on at
once with whatever its inputs say. The sketch must hold all four low until a new command comes.
JP2 (BENCH, open by default, marked OPEN IN LOAF) pulls the line high
through R8 (10k) for use off the Loaf; leave it open in a Loaf.

### When the Nano resets

On a reset, a brown-out or a lost +5V the Nano lets go of its pins. R14-R17 (10k) then
take the four drive lines low within 1 us, and the A4957 pulls every gate low. C25
(1 nF) holds its RESET pin up for at least 8 us meanwhile. Without them the A4957 goes
to sleep first and lets the gates go (A4957-DS, Table 1): in simulation the FET that
carries the motor current then takes 0.36 ms to turn off, with 48 mJ in it at 10 A
and 144 mJ at 30 A, a stall, which can destroy it.

**Firmware must drop all four drive lines, wait at least 5 us, and only then lower
RESET1.** Do not pull the Nano out of its socket while the motor runs. If RESET1 goes
first, only R10-R13 (22k, gate to source) turn the FETs off: 0.08 ms at 30 A in
simulation, 32 mJ. `hardware/sim/check.py` checks all of this from the values on the sheets. Not
measured: a scope on Q1's gate during a reset, at low current, would settle it.

R10-R13 are not lower than 22k because the A4957 has to supply them: each gate that is on
takes 0.6 mA, from VREG or, at a high-side FET, from its 330 nF bootstrap capacitor. A
high side that is held on is therefore recharged one or two times per millisecond, by a short
turn-on of the low side.

### Ratings

| Item | Rating |
| --- | --- |
| Motor current, continuous | 10 A below 23 % and above 77 % duty, 8.5 A near 50 % |
| VBB (motor supply, J2.3 to J2.2) | 7 to 24 V |
| Logic | 5 V from the slice bus (Nano and A4957 VDD) |

- **Fuse the motor supply.** An inline 15 A fuse in the supply's + lead, at
  the supply, is required. The board has no fuse, no current limit or
  current sense, and no reverse-polarity protection; D2 (SMCJ26A) clamps
  VBB transients only (about 35 V at 10 A, under the FETs' 40 V).
- **8.5 A near 50 % duty** is C5's and C6's ripple rating: 2.5 A each at
  100 kHz, times Panasonic's 0.85 at 20 kHz, 4.25 A together. The bridge draws
  I x sqrt(D x (1 - D)) from them, 5.0 A at 10 A and 50 %. It stands until
  [#4](https://github.com/feastorg/Slice_GDHB/issues/4) measures their
  temperature.
- **A braking motor pushes current back into the supply.** Use a battery, or a
  supply that can sink it, or an external brake resistor with its own switch.
  A supply that cannot sink lets 10 A lift C5 and C6 from 24 V to 29 V in
  0.22 ms. D2 then has to absorb about 300 W, which it can do for milliseconds
  only. Ramp the duty cycle down slowly.
- **Commands under about 2.3 % at 20 kHz do nothing.** The dead time, 0.82 to
  1.15 us, is taken off every pulse.
- **Use synchronous rectification.** At 10 A a body diode carrying the
  freewheel current dissipates about 4 W. Drive leg A at 20 kHz with
  complementary AHI/ALO (Timer1 OC1A/OC1B) and hold leg B static for
  direction. **In reverse (BHI high) the motor gets 100 % minus AHI's duty:** standstill is AHI at
  100 %, and a sketch that only swaps BHI and BLO at 0 % starts the motor at full speed.
- **Run the hardware watchdog.** Timer1 keeps the PWM going when a sketch hangs.
- **FAULT stays LOW when J2's supply comes after +5V.** The A4957 keeps that undervoltage fault until
  one of its inputs rises or RESET goes low (A4957-DS, Table 2): switch J2's supply on first, or pulse
  RESET1 with all four inputs low.
- **Ramp the duty cycle (soft start).** The bridge has 440 uF of bulk
  capacitance and no inrush or current limiting.
- **Order 1 oz copper on all four layers** (1.6 mm); the copper is sized
  for 10 A at about a 20 C rise on 1 oz (IPC-2221; 22 C at Q4's source pads).
- PGND (FET sources, bulk caps, J2.2) joins the logic GND only at NT2,
  beside U2.

### Bill of materials

`documentation/BOM_GDHB_v0.ods` and `documentation/BREAD_Slice.csv` predate
this revision (they list the old parts and counts) and are stale. Take the
BOM from the schematic (KiCad: Tools > Generate BOM, or
`kicad-cli sch export bom`); the MPN field carries the part numbers.

### Design notes

- **Rdead1 is 30 k: 960 ns of dead time, 815 ns at the least.** It was 3 k,
  180 ns, and both FETs of a leg would have conducted together. A FET that
  turns off discharges its gate through 10 ohm and the driver's 6 to 12 ohm.
  With typical parts that takes about 250 ns cold and 350 ns hot, and about
  700 ns with the slowest FET. In simulation at 24 V and 10 A, 180 ns gives a
  supply peak of 50 to 70 A cold and 130 to 150 A hot with typical parts, and
  about 600 A with the slowest. At 815 ns it is 14 to 16 A, the same as with no
  overlap. 30 k is also the only value the A4957 datasheet gives limits for
  (p. 4), at 25 C. The cost is up to 0.46 W more in the FET whose body diode
  conducts. `hardware/sim/check.py` checks this from the values on the driver
  sheet: run `python3 hardware/sim/check.py`, with `ngspice` on PATH.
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
  average load at 20 kHz with one leg switching, with 22k at each
  gate, is about 5 mA typical and 7 mA at worst: inside the 8 mA its
  12.65 V minimum is specified at with more than 9 V on J2 (p. 4).
  Below 9 V the limit is 6 mA, and 5 mA under 7.5 V, so VREG can fall
  below 12.65 V. The FETs are specified at 4.5 V of gate drive, and
  the lockout switches the gates off before that matters.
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
