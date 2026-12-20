# Test tutorials for the hardware

A **test tutorial** is one bench step, written down so the next person does not
pay for it twice: what we tried, the lesson at the top, the code that ran, the
photos. Nothing here is a product test.

Three words, kept apart on purpose:

- **Test tutorial** (this folder) — a step on the way in: plug in, upload,
  watch, record what it taught.
- **Version** (`../esp32-devkit/`) — a fix to code that has already run once.
  Nothing gets a version number before something has blinked.
- **Trial** — a run of the *finished* end product, documented as a trial. We
  are not there yet; this folder is the road to it, not the trial.

| test | date | what we tried | what it taught | result |
|---|---|---|---|---|
| [1 — the screen lit](test-1-the-screen-lit/) | 2026-12-20/21 | first upload of the bench check on Xenia's WROOM | install the libraries named in the sketch's comment block before the first upload; the four wire rows are real | screen up at 0x3C, DHT reading 29.2 C / 56 %; both photos in |
