# ESP32 dev kit (WROOM)

The board on the bench today: micro USB, 30 pins, 3.3 V logic, GPIO 34 to 39
input only (which is what an analog mic wants). Per-version folders live in
this directory.

The current version is whatever `VERSION` says (0.7). Do not take the number from
this file.

v0.7 is a pin proof, not a new face: it holds the board check that ran on the
bench and the table it measured. The face files still sit in v0.6, because
touch and mic have not been measured yet.

The early versions disagree, and that disagreement is why the table exists.

- The OLED agrees everywhere: SDA 21, SCL 22, address 0x3C, in v0.1, v0.3 and
  v0.5, and 0x3C is the address the panel on the bench answers at.
- Nothing else agrees. v0.1 has buttons on 4 and 5. v0.3 keeps button A on 4,
  moves the second to 18, and puts touch on 13, PIR on 19, IR on 23. v0.5 drops
  the buttons and assumes touch on 4, PIR on 27, mic on 34.
- The collision to know about: v0.3's touch is 13 while v0.5's touch is 4, and 4
  is v0.3's button A. Wiring both versions' assumptions at once puts a button
  and the foil pad on one pin.

v0.6 is built: `pins.h` is the table, one column per board, dev-kit column read
off this folder's v0.3 sketch, S3 column an `#error` until the board is on the
bench. v0.6 also fixes the two collisions above (touch 4 to 13, mic 34 to 36).

v0.7 turns four rows of that table from a source into a measurement. On
2026-12-21 the board check in [v0.7](v0.7) brought the panel up at 0x3C on
SDA 21 / SCL 22 and read a real 29.2 C / 56 % off a DHT on GPIO16. Those four
rows now say MEASURED in `pins.h`; every other row still says where it came
from. Touch 13 and mic 36 remain inherited from v0.3 and are the next two
rows to earn the same word.

When the ESP32-C3 arrives it gets its own folder and starts at v0.1, because it
has fewer pins and a different map. Its first README line names the dev-kit
version it was ported from, so nobody compares a v0.1 and a v0.1 that are not
peers.
