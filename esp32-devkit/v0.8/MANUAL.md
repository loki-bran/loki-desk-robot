# The desk robot brain — bench manual (draft, v0.8)

This gets the brain onto an ESP32 dev kit and onto a little screen, then tells
you what the four common failures look like before you start guessing. Written
from what happened on the bench here, and it says which lines were seen there
and which were reasoned.

## What to do

1. Install two libraries and pick one board name.
2. Wire four jumper leads, then flash the bench check and read the screen.
3. Flash the face. If either step misbehaves, go to `When it does not come up`
   and match what you see, not what you suspect.

## What you have

- **ESP32 dev kit**, WROOM, 30 pins, micro USB. Any dev kit of that shape will
  do; the pin numbers in this manual are the ones this build was measured on.
- **A 128x64 OLED on I2C**, address `0x3C` on the kit used here. `0x3D` is the
  other common one and the manual says what to do about it.
- **A DHT11 temperature and humidity module.** The one on this bench reports
  tenths of a degree, which a DHT11 should not; see the note in step 4.
- **Four jumper leads**, and one more pair per sensor if you fit the face.
- **Arduino IDE** (or `arduino-cli`) with the ESP32 core installed.
- **Libraries:** `Adafruit SSD1306`, `Adafruit GFX Library`, `DHT sensor
  library` (Adafruit's). The library manager pulls the small dependencies
  itself.

## In plain words

The screen and the temperature sensor are two boards that listen on wires. Each
wire lands on a numbered pin, and a wrong number is never reported: the screen
stays black, the sensor returns `nan`, and both look exactly like a dead part.
So the first thing to flash is not the robot. It is a sketch that says which
pins it is on, loudly enough that a wrong choice can only look like one thing.

```
   ESP32 dev kit            module                what proves it
   GPIO21  ---------------  OLED SDA              the panel answers at 0x3C
   GPIO22  ---------------  OLED SCL              same answer
   3V3     ---------------  OLED VCC
   GND     ---------------  OLED GND
   GPIO16  ---------------  DHT data              a real number: T 29.2 C
   3V3     ---------------  DHT VCC
   GND     ---------------  DHT GND
```

Boxes on this page are three kinds: a line starting with `$` is a command you
type, the unmarked lines under it are what the machine prints back, and any
other box is text that appears on the robot's own screen or in the serial log.

## Steps

### 1. Install, and pick the board

Arduino IDE, three libraries from the Library Manager, then:

- Board: `DOIT ESP32 DEVKIT V1` or `ESP32 Dev Module`. Both work on this
  hardware; they differ only in the flash defaults the IDE fills in.
- Port: whatever appears once the cable is in. If nothing appears, the cable is
  charge only. No upload setting fixes a charge-only cable.

The sketch keeps its pins in one file, `pins.h`. The board is chosen inside that
file too, and its default is the dev kit. Leave it.

### 2. Wire it, then flash the bench check

Wire as the picture says. Then open `loki_bench_check` and upload it.

The screen should come up saying:

```
Loki
v0.7-a bench check
SDA 21 / SCL 22
T 29.2 C  H 56 %
```

The first three lines are fixed. The last one moves every two seconds with the
room. Real numbers on the bottom line prove the sensor's data wire. A screen
that answers proves the two screen wires and the address in one go.

### 3. Flash the face

Same wiring, plus the sensors if you have them: a foil pad to GPIO13 for touch,
and any passive-infrared module's OUT to GPIO19. The microphone goes to
GPIO36, which is input only. Upload `loki_face`.

The serial log at 115200 baud starts with two lines:

```
{"t":0,"type":"pins","payload":{"version":"0.8","sda":21,"scl":22,"addr":60,"oled":1}}
{"t":0,"type":"boot","payload":{"boots":1,"reason":"power_on"}}
```

`"oled":1` means the address answered. `"oled":0` means it did not, and the next
line on the serial port says which pins it tried. The panel shows the face and
the boot number. Unplug and plug it back and the number goes up.

### 4. Two things worth knowing before you trust it

- **One tenth is not certain.** `T 29.2` has a decimal, and a DHT11 does not
  report them. Either the part on this bench is a DHT22/AM2302 wearing a DHT11
  label, or the library is smoothing. Watch whether the tenths ever change while
  the room cools. If they never leave `.0`, the part is a DHT11 and the sketch's
  `#define` is right. If they do move, change `DHT11` to `DHT22` in the sketch;
  DSM-11 parts are slow and give `nan` at that speed.
- **Touch and mic are assumed, and say so.** The screen and the sensor lines in
  `pins.h` were measured on this board. Touch and microphone were taken from an
  earlier sketch and are marked `INHERITED`. If the face never shows `happy`
  when you touch the foil, the touch line is the first thing to calibrate, not
  the brain.

## When it does not come up

Match the line you see. Each entry says what it is and what to do, and the last
line of each says how well this is known.

### 1. `OLED: no answer at 0x3C` (the bench check prints the same thing)

**What it is:** nothing ACKed at that address. Only three things cause it:
swapped data and clock, a module wired to 5 V, or the other address.

**Do this, in this order:**

1. Swap SDA and SCL. It is the most common mistake and it costs nothing. SCL is
   the clock and SDA the data; the modules do not label them consistently.
2. Move the panel's VCC to 3V3 if it is on 5 V. Most of these panels take both,
   some do not.
3. Open `pins.h` and change `PIN_OLED_ADDR` from `0x3C` to `0x3D`. Reflash. If
   the panel answers now, that was it.

**Why the sketch can say this at all:** the Adafruit library's own `begin()`
returns true whenever it allocated its buffer, which it always does. On this
bench a module sitting at `0x3D` printed "OLED up at 0x3C" and stayed black, so
the sketch sends the address and waits for an acknowledgement. Seen on the
bench: the address question. Reasoned: that a swapped pair and a 5 V module look
the same, though both are the standard causes.

### 2. `DHT: nan`

**What it is:** the sensor did not answer a read. `nan` is what the library
returns when the line never comes back.

**Do this:**

1. Check the data lead is on GPIO16. On this board that pin is also silked
   `RX2`; the sketch never opens `Serial2`, so it is free, and it is still the
   first wire people land one pin off.
2. Check the module's VCC is on 3V3, not the 5 V pin.
3. Check the library is installed. If it is missing the sketch does not compile
   at all, so a sketch that compiled and then printed `nan` has the library.
4. If it still prints `nan`, try the other sensor define. A DHT22/AM2302 needs
   `DHT22` in the sketch; a DHT11 will not answer a DHT22 read pattern.

**Seen on the bench:** the line moving to GPIO16 and numbers appearing. That is
the one thing this step is sure of.

### 3. It uploads, then the board resets in a loop or prints nothing

**What it is:** the image was built for a different chip.

**Do this:**

1. `Tools > Board`. If it says `ESP32-S3` or another chip with two USB ports,
   that is the fault. Set the dev kit name from step 1 and rebuild.
2. If the sketch itself refuses to compile with `S3 pin column is empty`, that is
   the point of the refusal: there is no pin table for that board yet, so a build
   would run on numbers nobody read. Use the dev kit column.

**Not yet seen here:** this bench has never flashed an S3 image at the dev kit.
The refusal to compile for S3 is a real, runnable check; the boot loop is the
expected consequence, not an observation.

### 4. The upload stops near the end, or says the sketch is too big

**What it is:** the partition scheme. The IDE picked an app slot smaller than
the sketch.

**Do this:**

1. `Tools > Partition Scheme`. Pick `Default 4MB with spiffs` or
   `Huge APP (3MB No OTA/1MB SPIFFS)`. The second one is the safe one if you
   later add a filesystem.
2. Re-upload. The board does not need to be rewired.

**Seen on the bench:** a bigger sketch of ours stopped at 95% and this fixed it.
On this kit it should not come up: the face is 358,289 bytes against a 1,310,720
byte default app slot, so a default installation fits with room. If you see it
here, something else grew the sketch.

### 5. The panel shows the boot line, then the face stays blank

**What it is:** the panel answered, so the bus is fine, but drawing stopped.

**Do this:**

1. Look at the serial log. If `"type":"say"` lines keep coming, the brain is
   running and only the drawing is stuck. That is a bug in this sketch, not your
   wiring, and worth reporting with the last twenty log lines.
2. If the log is silent too, press the reset button once and watch the log from
   the first line.

**Seen on the bench:** the headless path (panel absent, log continues) is built
and printed. The "blank after a good boot" case has not happened on this bench.
