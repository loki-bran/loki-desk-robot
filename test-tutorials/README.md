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

## When a test opens

Xenia's rule, 2026-12-21: **a new test opens when we light up the board, not
every edit.** One session at the bench with the board powered is one test, even
if it holds a failed build, the fix, and three more uploads. Reconnecting
everything and running the board again is the next test.

## Shape of one test

Her other rule, same day: "You add photo and explain what happened and what
was done to fix the problem." So every test has the same parts, in this order:

1. **The lesson** — one line at the top for whoever reads it next.
2. **The code** — the exact file that ran, with its hash.
3. **The photo of the failure**, captioned with what broke and how it was
   fixed, in the words of whoever hit it.
4. **The photo of it working**, captioned with what it should look like and
   the first two things to try when it does not.

A photo on its own is a picture. The caption is what makes it a lesson.

| test | date | what we tried | what it taught | result |
|---|---|---|---|---|
| [1 — the screen lit](test-1-the-screen-lit/) | 2026-12-20/21 | first upload of the bench check on Xenia's WROOM | install the libraries named in the sketch's comment block before the first upload; the four wire rows are real | screen up at 0x3C, DHT reading 29.2 C / 56 %; both photos in |
