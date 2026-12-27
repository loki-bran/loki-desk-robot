# v0.10 — the LDR moved, and the PIR is wired

v0.9 flashed and ran: the panel printed `LOKI SENSORS 0.9`, the DHT and the IR
module answered. Two things came off that bench run, and both are in this
folder.

**Nothing here has been on the board.** What is proven below is a syntax check,
a pin provenance proof and two self-tests. The first real read is hers.

## What changed, and why

1. **LDR: pin 34 → 35.** 34 was measured dead on her board on 2026-12-27. With
   the LDR wire in hole 23 and the IR wire in hole 34, a palm over the LDR
   flipped the line the panel prints as `IR` (so sensor and jumper were good),
   while the IR module sitting in 34 never moved its line, and touching 3V3
   straight onto the LDR wire had already failed to move `d` from 0. Sensor,
   jumper, code and her reading of the D34 silkscreen were all correct; the hole
   does not pass a signal. 35 is the nearest input-only pin, and the module
   drives it push-pull so it needs no pull-up. `PIN_POT` (also 35) is retired
   with the move: one pin, one name.
2. **PIR: wired and counted, not echoed.** v0.9 printed a motion line off a pin
   with nothing attached, and pin 19 floating reads HIGH, so the panel said
   `MOVING` forever. An unwarmed PIR prints HIGH too. So MOTION now waits out
   the module's 30 s settle, the panel prints the countdown while it does, a
   detection counts as a rising edge (one walk past is not one detection per
   second), and `PIR_WIRED 0` makes the panel say `PIR not wired` instead of
   printing a lie.

## Wiring, all four

| sensor | module pin | ESP32 hole |
|---|---|---|
| DHT11 | DATA | 16 (already proven) |
| LDR (blue MH board) | DO | **35** (was 34) |
| IR (LM393) | OUT | 23 |
| PIR (white dome) | OUT | **19** |

Every module gets 3V3 and GND except the PIR. **The PIR wants 5V** — the
HC-SR501 style part (white dome, two orange pots, a trigger jumper) is specified
4.5-20 V and will not settle reliably at 3.3 V, so VCC goes to the board's 5V
pin (the one silked `VIN`/`5V`, not a GPIO). Its OUT is 3.3 V logic, which the
ESP32 reads directly. *That is the datasheet claim, not a measurement on her
module.*

## What the panel should print

```
LOKI SENSORS 0.10
T 28.3C  H 65%
LDR DARK  d=1
IR  clear o=0
PIR quiet d=3
------------
4/4 up  n=42
pots: LDR+IR+PIR
```

First 30 seconds, the PIR lines are `PIR warm 24s` and the count reads `3/4 up`.
That countdown is the honest version of the lie: if it never reaches `4/4`,
the module is not seeing power or the pin is not in 19.

Serial, 115200, one object per second:

```
{"t":42000,"type":"sensors","payload":{"n":42,"dht_ok":1,"c":28.3,"h":65,"ldr_raw":1,"ldr_dark":1,"ir_out":0,"ir_near":1,"pir_raw":0,"pir_warm":1,"pir_motion":0,"pir_n":3}}
```

## The bench check, in four moves

1. Flash. The header must read **`LOKI SENSORS 0.10`** — if it still says 0.9,
   the upload did not take, and nothing below means anything.
2. Wait for `PIR warm` to stop counting down and the count to reach `4/4`.
3. Palm the LDR. `d` must flip 0→1·1→0. If it stays 0, the wire is not in 35.
4. After warm-up, one walk past the PIR: `MOVING` for a few seconds, `d` up by
   exactly **one**. `d` climbing every second means the module is in retrigger
   mode and the pots or the jumper need setting, not the code.

## Files

- `loki_sensors.ino` the sketch. Every pin from `pins.h`, none in the file.
- `pins.h` v0.8's table; `PIN_LDR`, `PIN_IR`, `PIN_PIR` rows now carry the
  12-27 bench readings, the rest still INHERITED and labelled so.
- `pincheck.py` four checks: no number at a pin site; values followed pins.h
  through a +100 renumber; a literal in place of a name goes red; a literal
  inside a live call stays put and goes red.
- `check.sh` syntax check against stubs, no board.
- `stubs/` includes `DHT.h`.
- `PINS.md` the bench wiring sheet: every module, its hole, and its power
  rail on one page, plus the pins to leave alone. Print it before
  reassembly.
- `VERSION` the number 0.10.

## Receipts, from this folder

```
$ ./check.sh
syntax ok (devkit column)
$ ./check.sh s3
pins.h:75:2: error: #error "S3 pin column is empty: ..."
$ python3 pincheck.py
1. no number at a pin site: PASS
2. every PIN_* handed to a call followed pins.h (7 used, 7 traced, 0 stray): PASS
3. self-test, a literal in place of a name: PASS (check 1 caught 1)
4. self-test, a literal inside a live call: 8 of 9 reads followed pins.h, 1 held: PASS
RESULT: PASS
```

## What is not proven

- The sketch has never been flashed. No read in this folder came off a board.
- Pin 35 has not been read yet. What is measured is that 34 does not read; 35 is
  the nearest input-only neighbour, not a proven pin. Her 12-27 late bench run
  then read 0 on 35 too, so the sheet in `PINS.md` marks it UNPROVEN and the
  open question (pin path or the module's DO) is written at the bottom there.
- PIR on 19 has never answered. OUT polarity (`HIGH` = motion) and the 5 V
  supply requirement are datasheet claims for this class of module.
- IR polarity and the LDR's HIGH-means-dark assumption were confirmed on her
  bench on 12-27 by eye and by the panel; the exact `o=` and `d=` values are
  still typicals.
- The DHT11 will not be read faster than 1 Hz, so the loop is one read per
  second by design.
