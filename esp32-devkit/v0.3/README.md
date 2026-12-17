# v0.3 — senses and spiking neurons

Xenia's copy, delivered 2026-12-17. Landed **exactly as sent**: filename
`loki_v3.ino`, bytes unchanged, nothing renamed or reformatted.

    bytes    32001
    sha256   7ea62acdad1293a372a9b794a3b34c1301a4bf5591a5d61f9ad0af1d5723969d

What it does: v0.1's face plus eight leaky integrate-and-fire neurons (bright,
warm, near, touch, motion, hit, joy, fear), two learned synapses (`near>joy`,
`near>fear`), timestamped events in a ring log, and a WiFi web server serving
`/log` and `/day`. Sensors are opt-in per part: pot, touch foil, LDR, DHT11, IR
obstacle and PIR each have a `HAVE_*` switch, default off, because an unwired
input floats and fires ghost reactions.

Learning in this version is event-based STDP, not the two-trace scheme: a
teacher spike (touch drove joy, hit drove fear) shortly after a `near` spike
strengthens the synapse (`A_PLUS` 0.06, at most one update per 1.5 s); a `near`
burst shortly after a teacher spike weakens it (`A_MINUS` 0.03). `A_PLUS` is
larger than `A_MINUS` here, so this file does not carry the wrong-order
depression defect that v0.5's harness is built to measure.

Pins named in the file: OLED 21/22, buttons 4 and 18, LDR 34, pot 35, touch 13,
DHT11 16, IR 23, PIR 19, LEDs 17/32/14, RGB 26/27/33, buzzer 25.

Serial: `p` live values, `d` weights, `l` log, `s <a> <b>` set weights,
`r` reset, `f 1..7` force a reaction.
