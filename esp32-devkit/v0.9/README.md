# v0.9 — three inputs on the measured table

v0.8 is the face and stays flashed, untouched, as the fallback. This is a
separate sketch folder: `loki_sensors.ino` reads the DHT (already proven on the
bench), the LDR module and the IR obstacle module, prints all three to the same
panel and one JSON line per second to Serial.

**Nothing here has been on the board yet.** What is proven below is a syntax
check, a pin provenance proof, and two self-tests. What is not proven is the
first real read, and that is hers to do.

## Files

- `loki_sensors.ino` the sketch. Every pin from `pins.h`, none in the file.
- `pins.h` v0.8's table, unchanged: four MEASURED rows (SDA 21, SCL 22, addr
  0x3C, DHT 16), the rest INHERITED and labelled so.
- `pincheck.py` four checks: no number at a pin site; values followed pins.h
  through a +100 renumber; a literal in place of a name goes red; a literal
  inside a live call stays put and goes red.
- `check.sh` syntax check against stubs, no board.
- `stubs/` includes `DHT.h`, a stub for the Adafruit DHT library.
- `VERSION` the number 0.9.

## What the sketch prints

```
LOKI SENSORS 0.9
T 28.3C  H 65%
LDR DARK  d=1
IR  clear o=0
PIR quiet
------------
3/3 up  n=14
pots set LDR+IR
```

Serial, 115200, one object per second:

```
{"t":14000,"type":"sensors","payload":{"n":14,"dht_ok":1,"c":28.3,"h":65,"ldr_raw":1,"ldr_dark":1,"ir_out":0,"ir_near":1,"pir":0}}
```

## Three things the code cannot decide for you

1. **The LDR board is digital only.** Xenia's blue MH-series board has VCC /
   GND / DO. The comparator decides light-or-dark and the blue pot moves the
   trip point, so there is no threshold in the code to tune. Turn the pot until
   `d=1` flips while your hand covers the sensor. If a bare LDR with a resistor
   is ever wired to the same pin, set `LDR_HAS_AO` to 1 in the sketch and it
   reads a real ADC level against `LDR_DARK_LEVEL` (1500 counts).
2. **IR polarity is typical, not measured.** On LM393 modules OUT goes LOW when
   something is in front. The sketch prints both the raw level (`o=`) and its
   reading of it (`NEAR`/`clear`), so if my assumption is backwards the panel
   says so without a rebuild.
3. **PIR needs about 30 s** after power-up before it stops lying, and it stays
   HIGH for a few seconds after each detection. The boot screen says so.

## Libraries

v0.8's two (Wire, Adafruit SSD1306 + GFX) plus **Adafruit DHT sensor library**,
which itself needs **Adafruit Unified Sensor**. If the panel says
`DHT no answer` and Serial prints `-999`, check that before the wiring.

## Receipts, from this folder

```
$ ./check.sh
syntax ok (devkit column)
$ ./check.sh s3
pins.h:66:2: error: #error "S3 pin column is empty: ..."
$ python3 pincheck.py
... (full output in the commit message)
RESULT: PASS
```

`pincheck.py` needed two fixes before it could be trusted, both recorded here
because both are the same mistake this project keeps finding: check 2 zipped
two lists index by index, so the call the `#if LDR_HAS_AO` branch removed
shifted every pairing after it and eight values still printed `moved`; and the
argument splitter cut on `,` and `)` without tracking depth, so a macro that
expands to `(121)` came back as an empty string. Paired per label, and walked
through the parentheses, it goes red on both self-tests.

## What is not proven

- The sketch has never been flashed. No read in this folder came off a board.
- IR polarity and the LDR's HIGH-means-dark assumption are labelled typical, not
  measured.
- PIR on 19 is still INHERITED from v0.3's sketch. Nothing has answered on it.
- Reading three inputs every second does not disturb the DHT, but the DHT11 will
  not be read faster than 1 Hz, so the loop is one read per second by design.
