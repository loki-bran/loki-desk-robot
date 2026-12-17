# v0.6 — one pin table, and words that get quieter

v0.5's brain and sketch, with two changes:

1. **Every pin number now lives in `pins.h`.** One table, one column per board.
   No other file in this folder contains a pin number.
2. **Habituation.** A repeated stimulus counts less the more often it arrives,
   on its own clock, and recovers when it stops. Clingy's absence clock now
   peaks and lets go instead of ratcheting upward forever.

**You need:** gcc for the harness. Arduino IDE with Adafruit SSD1306 and
Adafruit GFX for the sketch.

**What you have:**

- `pins.h` the only place a pin number lives. Dev-kit column filled from
  Xenia's v0.3 sketch; S3 column is a deliberate `#error`.
- `loki_brain.h` the brain: 3 inputs, 6 neurons, 5 moods, per-channel
  habituation, plain C99.
- `harness.c` the measurement: four blocks, fixed seeds, no hardware.
- `loki_face.ino` the ESP32 plumbing. Reads pins from `pins.h` only.
- `example-run.txt` output of the command below, committed so a fresh build
  can be diffed against it.
- `notes.md` what changed, the numbers, and what is still not proven.

## Run the measurement

```
$ gcc -O2 harness.c -o harness
$ ./harness
```

No `-lm`: the decays are written as per-step factors, so the build stays one
command.

## Habituation, as a pair of rows

Same six seeds, same ten seconds of scritching at about 8 Hz, only the `hab`
column differs:

| seed | hab 0 | hab 1 | h[scritch] at 10 s |
|---|---|---|---|
| 1 | 59 happy | 38 | 0.37 |
| 7 | 67 | 49 | 0.41 |
| 13 | 70 | 54 | 0.41 |
| 42 | 68 | 52 | 0.39 |
| 99 | 65 | 52 | 0.39 |
| 1234 | 65 | 48 | 0.40 |

That is 20 to 36 percent fewer happy spikes for the same hand doing the same
thing, and `h[scritch]` is printed beside the count so the drop has a cause
visible in its own row.

The `hab 0` block keeps v0.5's numbers exactly: happy totals 59, 67, 70, 68,
65, 65 and last-2 s shares 14, 16, 16, 17, 17, 17, the same as v0.5's
`example-run.txt`. The change did not disturb the thing v0.5 proved.

**What is exempt, on purpose:** `h[loud]` stays 0.00 through all three shouts,
and the printout shows it. A robot that habituates to a raised voice stops
flinching at the one thing it should never get used to.

## Clingy: the clock peaks, then lets go

Three seconds of hand, then 180 s empty:

| | clingy face from | until | clingy spikes | final face |
|---|---|---|---|---|
| habituation off | 8 s | 98 s | 1128 | 4 (sleepy) |
| habituation on | 8 s | 97 s | 1079 | 4 (sleepy) |

v0.5 held at `L 16.92` and `face 2` for the whole window and would have held
all night. In v0.6 the face comes back down on its own at about a minute and a
half of no hand.

The honest part: habituation barely moved this. 1128 spikes against 1079 is
about four percent, and one second. The fade comes from the clock now having a
peak, not from habituation. Habituation's visible effect in this build is on
the scritch channel.

## Pins

`pins.h` selects a column with `LOKI_BOARD`. The dev-kit column is read from
the pin block of Xenia's v0.3 sketch, which is the only pin list written
beside a board she owns. It is a source, not a measurement: nothing here claims
a wire is on a pin.

Two corrections against v0.5:

- **touch** was GPIO 4, which v0.3 uses for button A. It is now 13 (also
  touch-capable, and free in v0.3's map).
- **mic** was GPIO 34, which v0.3 gives to the LDR. It is now 36, input only
  and on ADC1, so it works with WiFi up.

Selecting the S3 column fails on purpose (`./check.sh s3`):

```
In file included from loki_face.ino:14:
pins.h:59:2: error: #error "S3 pin column is empty: the N16R8 board is not on the bench yet. Fill pins.h for it before building."
```

Every error after that one is fallout: the sketch cannot find `PIN_OLED_SDA`
or `PIN_TOUCH` because the column that would define them is missing. An empty
column that refuses to compile is better than a wrong one that silently builds.

## Check the sketch without the board

`stubs/` holds six fake Arduino headers, enough for a syntax and type check.

```
$ ./check.sh
$ ./check.sh s3
```

The first prints `syntax ok (devkit column)`. The second is meant to fail.

## What is not proven here

- The sketch has **not** been flashed. It passes a C++ syntax check against
  stub headers, which catches typos and missing names, not wiring.
- The habituation rates are three channels by hand (`scritch`, `near`, `loud`):
  d 0.0050 / 0.0030 / 0.0000, recovery 120 s / 60 s / never. The shape is
  stolen from mille-okws/pestinha's per-channel table; the numbers were picked
  on this harness, not copied from it, and one afternoon of a real hand will
  move them.
- Whether a **second** absence reads lighter than the first is untested. The
  first absence saturates the readout at 16.92, so a difference would be
  invisible in the number I print, and a saturating output is the wrong place
  to look for it.

## Terms

`scritch` is the input name in the log, not "petting": a pad under foil measures
a hand arriving and leaving, which is not the same thing as a social act.
