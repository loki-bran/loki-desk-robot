# v0.6 notes

v0.5's notes are in `../v0.5/notes.md` and still describe how the brain came
about. This file covers only what changed here.

## Why two changes in one version

Xenia asked for both in the same go: the pin table and the habituation. They
are also the same defect wearing two coats. v0.5 had a pin block copied by
memory and a clingy clock with no ceiling; both were numbers nobody had read
off anything.

## Pins

The dev-kit column comes from the pin block at the top of Xenia's v0.3 sketch,
sent 2026-12-17 and committed as `../v0.3/loki_v3.ino`. Two of v0.5's three
assumed pins were wrong against it:

| signal | v0.5 assumed | v0.3 says | now |
|---|---|---|---|
| touch | 4 | 13 | 13 |
| PIR | 27 | 19 | 19 |
| mic | 34 | no mic in v0.3 | 36, input only, ADC1 |

GPIO 4 is v0.3's button A, so a v0.5 build on a v0.3-wired bench would have
read the button as a hand and never seen the foil. GPIO 34 is v0.3's LDR. The
mic moved to 36 rather than 34 because 36 is free, input only, and on ADC1,
which keeps working with WiFi up.

The S3 column is an `#error`, not a comment. A comment gets skipped; a build
that fails gets fixed.

## Habituation

One leaky value per input channel:

    h[i] += d on every stimulus
    h[i] *= (1 - dt/tau) every step
    the neuron sees in[i] * (1 - h[i])

Per-step rather than per-event decay is deliberate: the value recovers while
nothing is happening, which is the thing a hold-everything rule never does.

| channel | d | tau | why |
|---|---|---|---|
| scritch | 0.0050 | 120 s | a hand that keeps going stops being news |
| near | 0.0030 | 60 s | same, for approach |
| loud | 0.0000 | never | a shout must not fade |

Ten seconds of 8 Hz scritching lands `h[scritch]` between 0.32 and 0.41 across
the six seeds and costs 20 to 36 percent of the happy spikes. The pair of rows
is the proof; the `h` column printed beside the count is the receipt.

## Clingy

v0.5: `q` grew to a 45 s cap and the drive stayed at 1.35 forever, so the face
sat on clingy at `L 16.92` from t=25 s onward with no way back.

v0.6: the drive rises to a 25 s peak and then leaks with a 30 s constant. The
clingy face runs from 8 s to 98 s and then the brain returns to sleepy on its
own.

What I expected and did not get: habituation to make a second absence read
lighter. It barely touches the first one (1128 spikes against 1079, one second
earlier), and the second is untested because the readout saturates at 16.92 and
a saturated number cannot show a difference. That is the same failure as a test
at a dead setting: a green result from an instrument pinned at its ceiling.

## The check

`./check.sh` type-checks the sketch against `stubs/`, six fake Arduino headers.
It catches names and types, not wiring, and not whether the OLED is on the
other end of those pins. The sketch has still never been flashed.

## Owed

- A real hand on the bench to move the three habituation rates. The harness
  invented them and says so.
- The S3 column, when the N16R8 board arrives.
- A per-channel table that covers all eight of v0.3's inputs, not the three the
  brain uses today.
