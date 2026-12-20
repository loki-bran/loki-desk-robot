# Trials

A **trial** is a run on the bench: something got plugged in, uploaded, watched.
It records what happened, what we learned, the code, and the photos.

A **version** (in `../esp32-devkit/`) is a fix to code that has already run
once. That is the whole difference. Nothing gets a version number before
something has blinked.

| trial | date | what we tried | what it taught | result |
|---|---|---|---|---|
| [1 — the screen lit](trial-01-blink/) | 2026-12-20/21 | first upload of the bench check on Xenia's WROOM | install the libraries named in the sketch's comment block before the first upload; the four wire rows are real | screen up at 0x3C, DHT reading 29.2 C / 56 % |
