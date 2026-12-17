# ESP32 dev kit (WROOM)

The board on the bench today: micro USB, 30 pins, 3.3 V logic, GPIO 34 to 39
input only (which is what an analog mic wants). Per-version folders live in
this directory.

The current version is whatever `VERSION` says. Do not take the number from
this file.

Pins are not a table yet. v0.5 keeps its pin defines inside `loki_face.ino` and
every one of them is **assumed**, not read off a board. v0.6 moves them into a
single table with a column per board, and the dev-kit column gets filled from
the sketch that actually lights the OLED instead of from anyone's memory.

When the ESP32-C3 arrives it gets its own folder and starts at v0.1, because it
has fewer pins and a different map. Its first README line names the dev-kit
version it was ported from, so nobody compares a v0.1 and a v0.1 that are not
peers.
