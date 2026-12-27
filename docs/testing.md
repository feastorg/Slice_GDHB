---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. Steps 1 to 9 need no sketch. Steps 10 to 15 use the one in `firmware/`, and step 10
says what it must do before you go further. Step 15 needs a Loaf with its e-stop chain, which takes its own 5 V: a
Pi, or a third output at 5.0 V, limit 20 mA.

- **You need** two bench supplies, 12 V and 5 A or more, with current limits and output switches: **A** for
  the bus side, **B** for the bridge. Their minus terminals must not be joined: with both off and nothing
  connected, minus to minus reads open. A meter; an oscilloscope; a Nano with an empty sketch (nothing in
  `setup()` and `loop()`); jumper wires and a breadboard strip; 1 kΩ on two clip leads with a switch, the
  **stop lead**; two 47 Ω, 5 W or more; 2 Ω, 100 W, on a metal plate; a 10 A fuse in B's plus lead; a clamp;
  and a small brushed 12 V motor that takes under 1 A unloaded.
- **What can hurt:** when the stop is **released**, the bridge goes on at once with whatever its inputs say,
  so a motor can start by itself. Only the sketch can keep it off. Clamp the motor, put nothing on its
  shaft, and keep hands, hair and sleeves away. The board has no fuse and no current limit, and nothing
  protects it against reversed polarity: C5 and C6 can then burst. Take rings and watches off, and wear
  safety glasses. The 47 Ω and the 2 Ω get hot enough to burn.
- **USB alone keeps the bridge running,** as it feeds +5V. So switching A off is no stop.
- **"Switch on"** means: B, then A, then USB. **"Switch off"** means: open the stop lead, B off, USB out, A
  off. Then clip one 47 Ω across B's two wires at the supply's end until PWR IN reads under 1 V: C5 and C6
  can stay charged for minutes. Take it off again.
- **If something smokes, gets hot, or a motor does not stop: B first, at its output switch, then A, then
  USB.**
- **Where to clip.** Ground is J1 pins 1, 5 and 10 and J2's PWR GND: oscilloscope ground only there. "+5V"
  is the Nano socket's 5V hole: J2's side, 4th from the end away from "USB". The 2nd hole there is GND, and
  so is the 4th on J1's side. With the Nano in, "+5V" is the end of C12, near U2, that is nearer U2, and its
  other end is GND. J2's pins are named on the back: MOTOR+, PWR IN, PWR GND, MOTOR-.

## Before power

1. **Look.** Lay the board on something that does not conduct, with the Nano out.
   - U2 and Q1 to Q4: no solder bridges. U2's dot is at the triangle, facing C14.
   - C5 and C6: the black mark is the minus. C5's points toward the Nano's side of the board, C6's toward
     the edge with J2. Turned round, one can burst.
   - D2, on the back: its band is on J2's MOTOR+ side. Turned round, it shorts B.
   - JP2, on the back at "OPEN IN LOAF", is open and stays open. The two pads of JP1, near U2, have no part
     on them.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J1 pin 2 (12V) | J1 pin 1 (GND) | climbs above 10 kΩ | near 0: a short near U1 or C1 |
   | +5V | GND | climbs above 1 kΩ | near 0: a short near U1, U2 or D1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | open: solder it. Without it +5V follows the 12 V and destroys the logic and the Nano |
   | PWR IN | PWR GND | climbs above 10 kΩ | near 0: a short, or D2, C5 or C6 turned round |
   | PWR IN | MOTOR+, then MOTOR- | not near 0 | Q1, then Q3, is shorted |
   | MOTOR+, then MOTOR- | PWR GND | not near 0 | Q2, then Q4, is shorted |
   | R10 to R13, the end nearer the board's MOTOR+ end | its other end | 23 kΩ or less, not near 0 | near 0: a gate is shorted (Q1, Q2, Q3, Q4 in that order) |

## First power

3. **The bus side.** J2 empty, no stop lead. A: minus to J1 pin 1 ("GND", the end by the gear logo), plus to
   J1 pin 2 ("12V"), **limit 0.1 A**. Check the polarity at the wire ends with the meter first. Pin 3,
   beside the plus, is the bus clock: 12 V must not touch it. Set 6 V and switch A on: +5V stays near 0 V.
   Raise it slowly to 12 V: +5V comes at 7.2 to 8.1 V and reads 4.9 to 5.1 V, and under 0.02 A flows. Lower
   it: +5V goes at 6.0 to 7.4 V.
   - +5V above 5.2 V: A off at once, then check U1's pin 1. A at its limit: back to step 2.
   - +5V missing, or at other voltages: check R18, R19, U1 and L1.
4. **The bridge side.** Switch off. B: minus to PWR GND first, then plus to PWR IN, 12 V, **limit 0.1 A**.
   Check the polarity at the wire ends with the meter first. B on, A off: B charges C5 and C6 within a
   second, then shows under 5 mA (calculated), and PWR IN reads 12 V. If B stays at its limit: B off, back
   to step 2, and do not go on until the fault is found.
5. **Wake the driver.** Switch off. A wire from the socket's 5V hole to the breadboard strip, and one from
   the strip to A1 (J2's side, 11th hole). B on, **then** A: C9, the middle one of the three capacitors
   beside U2, reads 12.6 to 13.9 V from its end nearer U2 to its other end. A0 (12th hole) reads about 5 V:
   no fault. B shows under 20 mA (calculated).
   - C9 low: check C13, C9 and U2's joints. A0 near 0 V: A may have come on before B. Repeat in the right
     order; if it stays, check U2's joints. Put no load on until both are right.

## Functions without a sketch

The wires do here what the Nano will do later. Keep them away from the GND holes.

6. **The hardware stop, and one direction.** Switch off. 47 Ω from MOTOR+ to MOTOR-, B's limit 0.5 A. Leave
   the wire on A1 and add two from the strip to the socket's holes D9 and D6 (J1's side, 12th and 9th). Clip
   the stop lead, **open**, from the strip to J1 pin 6 ("ESTOP"). Meter: red on MOTOR+, black on MOTOR-.
   - Switch on: **0 V.** Close the stop lead: +11.6 to 12.1 V, and B shows 0.24 to 0.29 A. Only this proves
     that the 0 V came from the stop. Open it: 0 V at once.
   - Close it again: **the 12 V comes back by itself.** The hardware does not remember a stop. Only a sketch
     can, and until it does, connect no motor.
   - Voltage with the lead open: the stop does not work. Check U3, U4 and U5, go no further. 0 V with it
     closed: J1 pin 6 should read about 4.9 V; then check the wires, U5, Q1 and Q4, and A0 as in step 5.
7. **The other direction, and the brake.** Switch off, and move the two wires to D11 and D10 (14th and
   13th). Switch on, stop lead closed: -11.6 to -12.1 V. If not: check U4, Q2 and Q3.
   - Switch off, wires on D10 and D6, and again. MOTOR+ to MOTOR- reads 0 V, and **across R11 and across R13
     the meter reads 12 to 14 V**: both low sides are on. Open the stop lead: under 0.1 V on both. A0 still
     reads about 5 V. If one of the two stays up: the stop does not reach it. Check U4 and U5, go no
     further.
   - Then switch off, and take all wires, the stop lead and the 47 Ω off.

## USB and 12 V together

8. B off, and its wires off J2. All wires are out of the socket. Fit the Nano with the empty sketch, its USB
   socket over the word "USB". A's limit 0.5 A, A off, USB in: +5V reads 4.3 to 4.9 V, and A's plus lead
   about 4 V or less (both calculated). If +5V is outside 4 to 5.3 V: USB out, back to step 2.
9. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch A on with USB in: the peak stays under 5.5 V,
   and +5V then reads 4.9 to 5.1 V. This once: normally the 12 V comes first. Switch A off, wait 10 s, and
   repeat with the trigger halfway between the two readings of +5V: it must fire, or the first result proves
   nothing. Above 5.5 V: check R18 and R19, and until then never have USB and 12 V on together.

## Functions with a sketch

The sketch in [`firmware/`](../firmware/) is for the bench. It has not run on a board yet. From the repo's root,
`pio run -d firmware -t upload` builds it and loads it. Then `pio device monitor -d firmware` shows what it
prints, at 115200 baud, and sends each character you type. Opening the monitor usually resets the Nano: the
bridge is then off. Closing the monitor does not stop the motor: type `x` first.

| Type | What it does |
| --- | --- |
| `f`, `r` | the bridge on at 0 %, forward (MOTOR+ is plus) or reverse. It does this only from off or 0 %, so ramp down with `0` before you change the direction |
| `0`, `2`, `5` | ramps to 0, 25 or 50 %. Does nothing before `f` or `r` |
| `x` | everything off, at any time. A motor coasts. Let it stand still before the next `f` or `r`, which brake it |
| `HANG` | hangs the sketch, to test the watchdog |

Every second, and after each command, it prints one line, here at 25 % in reverse:

```text
D2=1 A0=1 A1=1 D6=0 D9=75% D11=1 motor=-25%
```

At the end it adds `STOP` in a stop, and `FAULT` after a fault, until the next `f` or `r`. While the line
shows A0=0, `f` and `r` do nothing: press the Nano's reset button. The LED is blue for the first second, then red
in a stop, amber after a fault, else green. Red wins over amber. On the desk, with the Nano alone, any values are
right: only the line has to come. In the board on USB alone, without the stop lead, it shows D2=0, A0=0, A1=1, the
rest 0 and `off`, and `STOP FAULT`; red is right.

10. **The sketch does this,** and no motor goes on J2 until you have seen it:
    - At the start D6, D9, D10 and D11 are LOW, then A1 goes HIGH and stays HIGH. In a stop or a fault the four
      go LOW.
    - D2 is the stop, LOW = stop, **without** the internal pull-up. After a stop, a fault (A0 LOW) or a
      reset nothing runs until a new `f` or `r`. What you typed before it was over does not count.
    - D9 and D10 are complementary at 20 kHz (Timer1), with D6 and D11 held: one HIGH, the other LOW. **In
      reverse (D11 HIGH) the motor gets 100 % minus D9's duty**, so standstill is D9 at 100 %. The sketch
      turns that round, so that 0 % means standstill in both directions.
    - The hardware watchdog runs, 250 ms. Timer1 keeps the PWM going when a sketch hangs: without the
      watchdog only the stop lead or B stops the motor.
    - The duty goes up **and down** by a ramp, 5 s for the full range. The direction changes only at 0.

    B off, and nothing on J2. Clip the stop lead, closed, from the Nano's 5V pin to J1 pin 6, with everything
    off. RESET and A7 beside 5V do no harm; GND is two pins away. Switch A on, then USB. With the oscilloscope:
    the four pins are LOW after the start and after a reset, and A1 is HIGH. Without B the driver reports a
    fault: the LED is amber, the line ends in `FAULT`, and `f` and `5` do nothing.
    - Switch off. B back on J2, minus first, polarity checked, 12 V, **limit 0.1 A**, nothing on MOTOR+ and
      MOTOR-. Switch on, close the stop lead: green, no `FAULT`. After `f` and `5` D9 shows 20 kHz and 50 %, D6 is HIGH and D11 LOW.
      After `x`, `r` and `2` D9 shows 75 %, D11 is HIGH and D6 LOW. If not: change the sketch.
    - `FAULT` with B on: B came on after A. Press the Nano's reset button. If it stays, back to step 5.
11. **PWM on a resistor.** Switch off. 47 Ω from MOTOR+ to MOTOR-. B back on J2, minus first, polarity
    checked, 12 V, limit 0.5 A. Switch on, close the stop lead.
    - `f`: the meter shows 0 V, 0.3 V at most. `2`: 2.5 to 3.0 V. `5`: 5.5 to 6.0 V (calculated; the dead
      time takes a little). A0 stays HIGH. Then `0`, wait until it is back at 0 V, and `r`: 0 V again, and
      `2` and `5` show the same with a minus.
    - If 25 % reads about 9 V in reverse: the sketch does not turn the duty round, and a motor would start
      at almost full speed. Change it, and connect no motor before it is right.
12. **The stop with the sketch.** Switch on, close the stop lead. At 50 %, open it: 0 V at once. Close it
    and wait 10 s: **it stays at 0 V** until a new `f` or `r`. Press the Nano's reset button at 50 %:
    0 V, and it stays there. Type `HANG` at 50 %: 0 V within a second, and it stays there. If the voltage
    comes back by itself, or stays: change the sketch, and connect no motor.
13. **A motor.** Switch off, and take the 47 Ω off. Clamp the motor, nothing on its shaft, and connect it to
    MOTOR+ and MOTOR-. Clip a 47 Ω across B's two wires at the supply's end instead, and leave it there: B
    cannot take back what a braking motor returns, and C5 and C6 alone take only 0.1 J between 12 and 24 V
    (calculated). Oscilloscope on PWR IN, B's limit 2 A.
    - Switch on with the stop lead **open**, then close it: the motor stands still. If it moves: B off.
    - `f`, then `2` and `5`: it turns, and B stays below its limit (the 47 Ω alone takes 0.26 A). Ramp
      down with `0` and watch PWR IN: it stays under 15 V, my own limit. Above that: B off, then a slower
      ramp (`RAMP_US` in the sketch). The same with `r`, once it stands still.
14. **Stop the motor.** At 50 %, open the stop lead: it coasts to a halt, as all four FETs are off. Close
    it: it stays still. At 50 % again, take USB out: it keeps turning, as A feeds the Nano. Now A off: it
    coasts. A on again: it stays still. With `x` a motor coasts, as after a stop. If it ever starts by itself:
    B off, and do not use the sketch.
15. **On a Loaf** with its
    [e-stop](https://github.com/feastorg/Loaf_x004/blob/main/docs/controller-wiring/index.md#e-stop) wired
    and no other Slice in it. Switch off, and take A's wires and the stop lead off. JP2 is open. B stays on
    J2, and its minus goes nowhere else: joined to the Loaf's, the bus ground carries motor current. Seat
    the Slice with the Loaf off and its stop pressed. **B on, then the Loaf on:** the motor stands still.
    The other way round the driver keeps a fault (step 5). Release the stop: still. USB in, `f`, `2`, press the
    stop: it coasts. Release it: it stays still. If it turns with the stop pressed: B off, and look at JP2.
    In both cases B off, USB out, Loaf off.

## At its limits

Switch off. Take the motor, the 47 Ω and the Nano out, and go back to A on J1, the wires on A1, D9 and D6,
and the stop lead, open, as in step 6.

16. **5 A.** 2 Ω from MOTOR+ to MOTOR-, B's limit 5 A, wires of 1.5 mm² or more. Switch on, close the stop
    lead: B limits, so PWR IN falls to about 10 V. PWR IN to MOTOR+, and MOTOR- to PWR GND, each read under
    0.05 V (calculated). Leave it on for ten minutes and stay beside it. The 2 Ω takes 50 W. Then switch off
    and touch Q1, Q4 and J2: they are no more than warm. If one is hot or drops more: check its joints.
17. **24 V, no motor.** Switch off, let the 2 Ω cool and **take it off: at 24 V it would take 12 A.** Take
    B's wires off J2. Set B to 24.0 V on the meter, limit 0.3 A, output off. Never above 25 V: D2 starts to
    conduct at about 29 V and burns. The two 47 Ω **in series** from MOTOR+ to MOTOR-. B back on J2, minus
    first. Switch on, stop lead open: 0 V. C9 reads 12.6 to 13.9 V, as at 12 V. Close the lead: 23.4 to 24.2
    V, and B shows 0.24 to 0.29 A. Open it: 0 V at once. Five minutes, then switch off (to empty C5 and C6,
    take one of the two 47 Ω off MOTOR+ and MOTOR- once B is off), take everything off, and set B back to 12
    V before anything else is connected.
    - B at its limit, or C9 outside: B off, and check D2, C13 and U2's joints.

**If you have an electronic load** for 70 W or more, it can replace the 2 Ω in step 16. Connect it with
everything off, plus to MOTOR+, minus to MOTOR-: reversed, it conducts like a diode. Constant current, 0 A
before every closing of the stop lead and after every stop: at 0 V it acts like a short. Once the voltage is
steady, raise it slowly to 4.5 A. B then does not limit, and PWR IN stays near 12 V. Never use it where the
bridge switches (11 to 15): many cannot follow 20 kHz.

**A board that passes this page is still not ready for** 10 A, a motor on more than 12 V, a loaded or
braking motor, or running unattended. The ringing at the gates and the heat at 10 A are not measured
([#4](https://github.com/feastorg/Slice_GDHB/issues/4)), and B must then be a battery or a supply that can
take current back. Also not tested: D1, INT, SYNC and I2C.

## Results

| What | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch commit, instruments | | | |
| 3: +5V comes, reads, goes | 7.2 to 8.1 V, 4.9 to 5.1 V, 6.0 to 7.4 V | | |
| 5: C9 / A0 | 12.6 to 13.9 V / about 5 V | | |
| 6, 7: MOTOR+ to MOTOR-, stop closed / open | ±11.6 to 12.1 V / 0 V | | |
| 7: across R11 and R13, brake / stop open | 12 to 14 V / under 0.1 V | | |
| 9: peak on +5V | under 5.5 V | | |
| 11: 0 / 25 / 50 %, both directions | 0 / 2.5 to 3.0 / 5.5 to 6.0 V | | |
| 13: PWR IN while ramping down | under 15 V | | |
| 16: drop at 5 A, plus side / minus side | under 0.05 V each | | |
| 17: MOTOR+ to MOTOR- / C9 at 24 V | 23.4 to 24.2 V / 12.6 to 13.9 V | | |
| 10, 12, 14 and 15: as written | yes | | |
