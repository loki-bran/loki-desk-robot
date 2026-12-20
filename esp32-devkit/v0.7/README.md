# v0.7 — the pin table, measured instead of assumed

v0.6 called its pin table a source: numbers read off Xenia's v0.3 sketch,
nothing claiming a wire was on a pin. This version closes that gap for the four
rows that matter right now. On 2026-12-20/21 the sketch in this folder was
flashed on her board and the panel came up reading:

```
Loki
v0.7-a bench check
SDA 21 / SCL 22
T 29.2 C  H 56 %
```

A screen that answers at `0x3C` proves the two I2C pins and the address. Real
temperature and humidity numbers prove the DHT data line. Everything else in
`pins.h` still says INHERITED on its own line, because it is.

**What is not in this folder:** the face. `loki_face.ino`, `loki_brain.h` and
the harness still live in [v0.6](../v0.6) with the numbers they shipped with.
v0.7 is the pin proof and a board check, not a new face. The face moves onto
this table once touch and mic are measured too.

**What you have:**

- `pins.h` the only place a pin number lives. Each row carries where it stands:
  MEASURED on the board, or INHERITED from a sketch.
- `loki_bench_check.ino` the board check. Pins from `pins.h` only; prints the
  panel's answer and the sensor's numbers every two seconds.
- `as_flashed/loki_bench_check.ino` the exact bytes that ran on her board,
  sha256 `c0888bcf3263b8bc1db55b5d35a1e806e127c5e950d48be30aaf0d9fda89960a`.
  Kept because the repo copy is a refactor of it, and a refactor is a place for
  a slip to hide.
- `VERSION` the number 0.7, so the folder name is read off it, never guessed.

**You need:** Arduino IDE or `arduino-cli` with the ESP32 core, plus Adafruit
SSD1306, Adafruit GFX and DHT sensor library (Adafruit's DHT package installs
Unified Sensor itself). Without those three the sketch does not compile, and
that is the whole dependency list.

## In plain words

The screen and the sensor listen on wires. Each wire lands on a numbered pin,
and a wrong number is not an error you get told about: the screen stays black
and the sensor returns `nan`, both looking exactly like a dead part. So the
first useful thing a desk robot can do is say which pins it is on, out loud, on
its own face. That is all this version does.

```
   board                    what is wired            what proves it
   GPIO21  ------------------- OLED SDA         panel answers at 0x3C
   GPIO22  ------------------- OLED SCL         same answer
   GPIO16  ------------------- DHT data         T 29.2 C  H 56 %
   3V3     ------------------- both VCC
   GND     ------------------- both GND
```

## Steps

1. Put the three libraries in. Board name: `DOIT ESP32 DEVKIT V1` or
   `ESP32 Dev Module`; both work, they differ only in the flash size defaults.

2. Wire it as the picture says: SDA to 21, SCL to 22, DHT data to 16, both
   modules to 3V3 and GND.

3. Upload. `Tools > Port` should show a serial device once the cable is in; if
   it shows nothing the cable is charge-only, and no amount of code fixes that.

4. Read the panel. Four lines, and the bottom line changes every two seconds
   with the room's temperature and humidity.

5. If it does not come up, the two failure lines are the two things that can
   be wrong, and the sketch prints which one:

   ```
   OLED: no answer at 0x3C. Check SDA 21, SCL 22, 3V3, GND.
   DHT: nan
   ```

   `no answer at 0x3C` is the screen side: a swapped SDA/SCL, a module on 5 V
   that wanted 3.3, or the other common address, `0x3D`. `DHT: nan` is the
   sensor side: data wire on the wrong pin (16, the one silked `RX2`), or the
   DHT library missing, which fails at compile time instead.

## What was checked here, and one thing that could not be

Compiled clean with `arduino-cli` on the ESP32 core 4.0.0:

```
$ arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 loki_bench_check
Sketch uses 328661 bytes (25%) of program storage space.
Global variables use 24800 bytes (7%) of dynamic memory, leaving 302880 bytes for local variables.
```

The repo copy and the as-flashed file are the same program: the diff is the
four `#define`s, one `#include`, and the two call sites that used the old pin
names, and both compile to the same 328,661 bytes of code and 24,800 of globals.

The obvious stronger check does not work, and it is worth saying so: comparing
the two `.bin` files proves nothing here, because two builds of the *same*
source in two build directories also differ (66 of the image's 328,816 bytes,
in the header hash field and the appended checksum). I tried the hash comparison
first, a control build of one source against itself killed it, and the claim
above is what is left standing.

## Open question on the bench

`T 29.2 C` has a decimal in it, and a DHT11 does not report decimals: it moves
in whole degrees. Either the part is an AM2302/DHT22 wearing a DHT11 label, or
the library is smoothing. Check it the cheap way: watch whether the printed
temperature ever lands on a tenth other than `.0` while the room slowly cools.
If it only ever prints `.0`, it is a DHT11 and the `#define` is right.

## The trap in this design

`pins.h` is the only place a pin number lives, except for the two strings the
screen prints: `SDA 21 / SCL 22`, and the error line that names the same
numbers. Text on a screen does not read `pins.h`, so if the wires move, the
code moves and the label lies. That is a one-line fix in this file and a
reflash, but a person reading the panel is reading a claim, not a measurement.
v0.8 should build those strings from the macros, so the label cannot drift.
