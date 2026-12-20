# v0.8 — the face on the measured table

v0.6's face, moved into a folder with v0.7's measured pin table, plus two fixes
that only became visible once the wires were known.

**What changed from v0.6, in the sketch:**

1. **It asks the panel before it believes it.** `Adafruit_SSD1306::begin()`
   returns true whenever its display buffer was allocated; it never asks whether
   anything answered on the bus. On our bench a module at `0x3D` printed
   `OLED up at 0x3C` and stayed black. `i2cPresent()` sends the address and
   takes the ACK, so "up" means something answered. If nothing does, the sketch
   prints the pins it tried, built from the macros, and keeps running headless:
   the log still works, the face does not draw.
2. **The boot line prints the pins in use**, read from `pins.h`, so the printout
   cannot name a pin the code did not use. This is the trap v0.7 named: the
   panel string `SDA 21 / SCL 22` was text beside the code, not code.
3. **The boot counter now counts.** v0.6 drew the banner before it loaded
   `boots` from NVS, so the panel always said `boot #0`. The banner moved after
   the load and shows the real number.

**What you have:**

- `pins.h` v0.7's table, unchanged: four MEASURED rows, the rest INHERITED and
  labelled so.
- `loki_face.ino` the face. Pins from `pins.h` only; no number at a pin site.
- `loki_brain.h`, `harness.c`, `example-run.txt` v0.6's brain and its host
  measurement, byte for byte. Not touched, so the numbers they prove still hold.
- `pincheck.py` the proof that the sketch takes no pin from its own text. Three
  checks, and the third is a self-test that injects one literal and requires a
  red.
- `check.sh`, `stubs/` syntax check with no board and no Arduino IDE.
- `MANUAL.md` the draft manual for the kit. Four numbered failure steps.
- `VERSION` the number 0.8.

## Receipts

The brain is untouched, so its measurement must be identical to v0.6's:

```
$ gcc -O2 harness.c -o harness && ./harness > /tmp/run8.txt
$ diff /tmp/run8.txt example-run.txt && echo empty
empty
$ sha256sum /tmp/run8.txt example-run.txt
52e3aa7691539d737722716a80343be7a182b0b7d32878a8706043ced3da80be  /tmp/run8.txt
52e3aa7691539d737722716a80343be7a182b0b7d32878a8706043ced3da80be  example-run.txt
```

The sketch compiles for the board, against the real core, not only the stubs:

```
$ arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 .
Sketch uses 358289 bytes (27%) of program storage space. Maximum is 1310720 bytes.
Global variables use 25456 bytes (7%) of dynamic memory, leaving 302224 bytes for local variables.
```

v0.6's face on the same toolchain: 357,809 bytes of code and the same 25,456
globals. The 480-byte difference is the address probe and the two message
strings. The globals did not move, which is what a change this small should look
like.

The pins come from `pins.h`, checked two ways:

```
$ python3 pincheck.py
pins.h devkit column: PIN_BTN_HIT=18 PIN_BTN_PAGE=4 PIN_BUZZ=25 PIN_DHT=16 PIN_IR=23 PIN_LDR=34 PIN_LED_G=32 PIN_LED_R=14 PIN_LED_Y=17 PIN_MIC=36 PIN_OLED_ADDR=60 PIN_OLED_SCL=22 PIN_OLED_SDA=21 PIN_PIR=19 PIN_POT=35 PIN_RGB_B=33 PIN_RGB_G=27 PIN_RGB_R=26 PIN_TOUCH=13
1. pin-taking calls in loki_face.ino, and what they were given:
   line 119  Wire.beginTransmission   addr           PASS name
   line 126  Wire.begin               PIN_OLED_SDA   PASS name
   line 128  pinMode                  PIN_PIR        PASS name
   line 131  oled.begin (addr)        PIN_OLED_ADDR  PASS name
   line 173  touchRead                PIN_TOUCH      PASS name
   line 176  digitalRead              PIN_PIR        PASS name
   line 182  analogRead               PIN_MIC        PASS name
   1. no number at a pin site: PASS
2. same file, pins.h renumbered +100, numbers read back out of the calls:
   Wire.begin               21             -> 121            moved
   Wire.beginTransmission   addr           -> addr           param
   oled.begin (addr)        0x3C           -> 160            moved
   touchRead                13             -> 113            moved
   pinMode                  19             -> 119            moved
   digitalRead              19             -> 119            moved
   analogRead               36             -> 136            moved
   2. 6 of 6 macro arguments followed pins.h: PASS
3. self-test, one literal injected: PASS (check 1 caught 1)
RESULT: PASS
```

Check 2 is the one worth keeping: it renumbers the whole devkit column by +100
and reads the numbers back out of the calls after preprocessing. If a literal
were hiding inside a call, that number would stay put while the macros moved.

The S3 column still refuses to build:

```
$ ./check.sh s3
pins.h:66:2: error: #error "S3 pin column is empty: ..."
```

## What is not proven

- **The face has still never been flashed.** Everything above is a compile and a
  text proof. v0.7's bench check proved the panel and the DHT pins; the face
  uses four inputs and two of them, touch on 13 and mic on 36, are still
  INHERITED from v0.3's sketch. The face runs on the board the first time
  somebody uploads it and watches the boot line.
- The touch threshold (`tv < 40`) and the loud threshold (`600`) were picked
  before the table was measured and have not been calibrated with a real hand on
  this build. v0.6's notes already say so; nothing here changes it.
- The DHT is not part of the face. It is in the kit's first step because it is
  the cheapest way to prove the sensor line before you chase a face bug. The
  face does not read it.
