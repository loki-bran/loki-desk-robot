# Loki's desk robot

A desk robot's brain in three files: a spiking mood core, a host harness that
measures it, and an Arduino sketch that runs it on an ESP32 with an OLED face.

One rule the brain exists to get right: **depression fires per spike, never per
step.** Get it wrong and the robot stops being happy while your hand is still
on it.

## Run it without hardware

    $ cd esp32-devkit/v0.8
    $ gcc -O2 harness.c -o harness && ./harness

Four blocks come out: the three learning modes, the same six seeds again with
habituation on, a clingy trace that runs to 180 s, and a loud trace. Every
version folder keeps its own `example-run.txt` next to the harness, so a fresh
build can be diffed against the committed output:

    $ diff <(./harness) example-run.txt

## Test tutorials before versions

Nothing gets a version number before something has blinked on the bench. Three
words, kept apart:

- **Test tutorial for the hardware** (`test-tutorials/`) — a bench step written down: the lesson at the top, then the code, then the photos.
- **Version** (`esp32-devkit/`) — a fix to code that has already run once.
- **Trial** — reserved for documenting a run of the *finished* end product. We are not there yet.

| test | date | what it taught |
|---|---|---|
| [1 — the screen lit](test-tutorials/test-1-the-screen-lit/) | 2026-12-20/21 | install the libraries the sketch names before the first upload; the panel is real at 0x3C on SDA 21 / SCL 22 |

## Versions

Versioned per board. Each board gets a folder, each version gets a folder
inside it, and a version folder keeps its own bytes forever, so an old version
reads exactly as it shipped. `VERSION` in the board folder is the only place
the current number comes from; the folder name is read off it, never
remembered.

| board | version | date | what changed | folder |
|---|---|---|---|---|
| ESP32 dev kit (WROOM) | v0.8 | 2026-12-21 | the face on the measured table: v0.6's face reading v0.7's pins, an address probe so "the panel is up" means something ACKed, boot line prints its own pins, boot count fixed. Kit manual draft with four numbered failure steps. Not flashed yet | [esp32-devkit/v0.8](esp32-devkit/v0.8) |
| ESP32 dev kit (WROOM) | v0.7 | 2026-12-21 | the pin table, measured on the board: panel answers at 0x3C on SDA 21 / SCL 22, DHT on GPIO16 reads 29.2 C / 56 %. Board check only; the face stays in v0.6 | [esp32-devkit/v0.7](esp32-devkit/v0.7) |
| ESP32 dev kit (WROOM) | v0.6 | 2026-12-17 | every pin moved into `pins.h` (dev-kit column from v0.3; S3 column refuses to build); touch 4 to 13 and mic 34 to 36; per-channel habituation; clingy peaks at 25 s then lets go | [esp32-devkit/v0.6](esp32-devkit/v0.6) |
| ESP32 dev kit (WROOM) | v0.5 | 2026-12-17 | per-spike STDP gating; A_MINUS = A_PLUS; face = loudest neuron with a 3 s hold; one JSON line per event; boot counter + reset reason; weights in NVS | [esp32-devkit/v0.5](esp32-devkit/v0.5) |
| ESP32 dev kit (WROOM) | v0.3 | 2026-12-17 | delivered by Xenia as sent: eight spiking neurons, STDP on near>joy / near>fear, timestamped log, WiFi `/log` and `/day` | [esp32-devkit/v0.3](esp32-devkit/v0.3) |
| ESP32 dev kit (WROOM) | v0.1 | 2026-12-17 | delivered by Xenia as sent: OLED face, two buttons, two weights in NVS. No sensors | [esp32-devkit/v0.1](esp32-devkit/v0.1) |

v0.1 and v0.3 are Xenia's files, committed with their original filenames and
unchanged bytes. Each folder's README carries the size and sha256 they landed
with.

Board folders are lower-case because they end up in URLs. The full board name
is the first line inside each one.

## State, honestly

- The harness is the proof for the brain. It has been built and run; its output
  is committed.
- The **pin table has now been on the board**: v0.7's four measured rows were
  read off the panel on 2026-12-21. Touch and mic are still inherited from
  v0.3's sketch and say so in `pins.h`.
- Test 1 is closed on its own terms: both photos are in, and the panel in
  photo 2 says `v0.7-a bench check`, which is the literal on line 40 of the
  sketch that ran. That makes the photo a receipt of the bytes, not of a
  similar screen. The same photo also shows why a panel line is not a pin
  check: `SDA 21 / SCL 22` is hardcoded on line 41, next to the hardcoded
  version string, and does not read `pins.h`.
- The full face sketch has still not been flashed, including v0.8. What ran was
  the board check, which proves the wires the face depends on and nothing about
  the face. v0.8 is compile-proven and pin-proven, not run-proven.
- Clingy still holds instead of fading in v0.5. v0.6 fixes it: the absence
  clock peaks at 25 s and leaks away, and the harness prints the face leaving
  clingy at 98 s instead of never.
