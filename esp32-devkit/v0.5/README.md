# v0.5

The first committed version. A spiking mood core, a host harness that measures
it, and the ESP32 sketch that runs it with an OLED face.

**You need:** gcc for the harness. Arduino IDE with Adafruit SSD1306 and
Adafruit GFX for the sketch.

**What you have:**

- `loki_brain.h` the whole brain: 3 inputs, 6 neurons, 5 moods, plain C99, fits
  anywhere.
- `harness.c` runs the brain on your machine with fixed seeds and prints
  counters. This is the measurement, not a demo.
- `loki_face.ino` the ESP32 plumbing: sensors in, face out, weights in NVS,
  one JSON line per event on serial at 115200.
- `example-run.txt` output of the command below, committed so a fresh build can
  be diffed against it.
- `notes.md` how this version came about, with the numbers and the source.

## Run the measurement

```
$ gcc -O2 harness.c -o harness
$ ./harness
```

On the two-second window the three blocks read like this, taking the happy
column as happy spikes over total mood spikes:

| block | happy in last 2 s | what it is |
|---|---|---|
| learning off | 5/5 to 9/9 | control: the happy neuron keeps firing on its own |
| per-step depression | 0/0 to 2/3 | the bug, from a trial build: depression ran every step instead of every spike |
| per-spike gating | 14/14 to 17/17 | this version |

The face column reads `face 0` (happy) in **every** row, broken ones included.
That is the reason the counters exist: the face cannot tell you the brain is
working, so the fix has to be proven on spikes.

## Pins are assumed

    OLED SSD1306 128x64   SDA 21 / SCL 22, address 0x3C
    PIR                   GPIO 27
    touch pad (foil)      GPIO 4
    mic (MAX4466)         GPIO 34, optional
    DS3231 RTC            same I2C bus, optional

None of this was read off a board, and the sketch has not been flashed. On an
ESP32-S3 N16R8 the mic pin does not exist at all: the octal PSRAM takes GPIO 33
to 37. Moving the pins into one table with a column per board is v0.6.

## Terms

`scritch` is the input name in the log, not "petting": a pad under foil measures
a hand arriving and leaving, which is not the same thing as a social act.
