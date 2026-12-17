# ESP32 dev kit (WROOM)

The board on the bench today: micro USB, 30 pins, 3.3 V logic, GPIO 34 to 39
input only (which is what an analog mic wants). Per-version folders live in
this directory.

The current version is whatever `VERSION` says. Do not take the number from
this file.

Pins are not a table yet, and the three versions here disagree.

- The OLED agrees everywhere: SDA 21, SCL 22, address 0x3C, in v0.1, v0.3 and
  v0.5, and 0x3C is the address the panel on the bench answers at.
- Nothing else agrees. v0.1 has buttons on 4 and 5. v0.3 keeps button A on 4,
  moves the second to 18, and puts touch on 13, PIR on 19, IR on 23. v0.5 drops
  the buttons and assumes touch on 4, PIR on 27, mic on 34.
- The collision to know about: v0.3's touch is 13 while v0.5's touch is 4, and 4
  is v0.3's button A. Wiring both versions' assumptions at once puts a button
  and the foil pad on one pin.

v0.6 is the pin table: one table, one column per board, dev-kit column read off
the sketch that actually lights the OLED, S3 column blank with a reason until
the board is on the bench.

When the ESP32-C3 arrives it gets its own folder and starts at v0.1, because it
has fewer pins and a different map. Its first README line names the dev-kit
version it was ported from, so nobody compares a v0.1 and a v0.1 that are not
peers.
