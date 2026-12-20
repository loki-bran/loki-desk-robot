# Test 1 — the screen lit

**What happened.** The first upload failed to build, then failed to light, not
because the code was wrong but because the three libraries it needs were not
installed on the machine doing the upload. After they were installed and the
board re-uploaded, the screen came up.

**The lesson, in one line, for whoever reads this next:** before the first
upload, install every library named in the sketch's comment block. A sketch
that lists its libraries but does not *instruct* you to install them is the
whole trouble. The list is at the top of `loki_bench_check.ino`:

```
Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library (Adafruit
  pulls Unified Sensor itself). Board: DOIT ESP32 DEVKIT V1 or ESP32 Dev Module.
```

Install those three from Arduino IDE → Tools → Manage Libraries, then upload.
Skipping that step reproduces photo 1.

## What the test proved

Not the face. Four wires and one sensor:

| what | value | how it was proved |
|---|---|---|
| OLED address | `0x3C` | the panel answered and drew |
| OLED SDA | GPIO 21 | the text arrived with the wire on 21 |
| OLED SCL | GPIO 22 | same |
| DHT data | GPIO 16 (silked RX2) | real numbers, 29.2 C / 56 % |

Two open notes from it, both honest:

- 29.2 C has a decimal, and a DHT11 does not report decimals. The part may be
  an AM2302/DHT22 wearing a DHT11 label. Test: watch whether the tenths move.
- 29.2 C is warm for a room. Either the part reads high or it was sitting near
  something warm. Not settled.

## The code

`loki_bench_check.ino` here is the exact file that ran, 1,745 bytes, sha256
`c0888bcf3263b8bc1db55b5d35a1e806e127c5e950d48be30aaf0d9fda89960a`. Same
bytes as `esp32-devkit/v0.7/as_flashed/`; kept here too so the record stands on
its own. `pins.h` next to it is the pin table the sketch reads.

## The photos, and what to do when yours does not match

Use them in order: try the upload first, and open a photo only when you are
stuck at that exact point. The captions are Xenia's, from the bench.

**If the build stops**, it is photo 1. Her words:

> "The code did not run because the DHT sensor library was not installed. If
> you run into the same problem, install DHT sensor library by Adafruit."

`photos/photo-1-error.jpg` is that failure on her machine: `DHT.h: No such
file or directory`, target ESP32 Dev Module on COM3.

**If it builds but the panel stays dark**, it is photo 2. Her words:

> "Once you've uploaded your code, this is what it should look like. If it
> does not: 1) try pressing the reset button. 2) unplug your board from your
> PC and check the wires, then replug and re-upload."

`photos/photo-2-blink.jpg` is the panel it should match. What it says, read
off the frame:

```
Loki
v0.7-a bench check
SDA 21 / SCL 22
T 29.2 C H 56 %
```

Photos are the test's receipts, not decoration: they are the only thing here
that a machine cannot be talked into. Photo 2 is a receipt of *these bytes* and
not just of a screen, because line 40 of `loki_bench_check.ino` is the literal

```c
  oled.println("v0.7-a bench check");
```

and the panel says `v0.7-a`. A different sketch would have to have been typed
to say that.

One thing photo 2 cannot prove: the `SDA 21 / SCL 22` line on screen is a
hardcoded string too (line 41), not a read of the pin table. It agrees with
`pins.h` today because someone typed the same numbers in both places. Move a
wire and re-upload, and that line will still say 21/22 while the panel stays
black. Keep that in mind before trusting a panel line as a pin check.
