# v0.1 — face only

Xenia's copy, delivered 2026-12-17. Landed **exactly as sent**: filename
`fox_face.ino`, bytes unchanged, nothing renamed or reformatted.

    bytes    5536
    sha256   5166efbcc8516269f718db4a80efdf211577a50f8b2af1a33b21e79443bda2f3

What it does: a fox-eyed OLED face with blinks and two moods, driven by two
buttons. Two placeholder synapse weights are stored in NVS so they survive a
power cycle. No sensors, no neurons yet.

Pins named in the file: OLED SDA 21 / SCL 22, button A 4, button B 5. OLED
address 0x3C.

Serial: `d` print weights, `s <a> <b>` set and save, `r` reset.
