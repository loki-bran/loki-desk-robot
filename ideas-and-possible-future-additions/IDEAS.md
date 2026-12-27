# Ideas and possible future additions

Nothing here is a promise. A line is an idea until it has a bench reading next to it.
Tags: **NEXT** (we agreed, waiting on a go) · **MAYBE** (good, not scheduled) · **OPEN** (a question to answer before deciding) · **NO** (considered and dropped, kept so we don't re-argue it).

Last touched: 2026-12-28.

## Bench and firmware
- **OTA updates** — push firmware to the WROOM over wifi, no cable. Makes every later test cost nothing. *NEXT, my pick for first.* Firmware should check who signed it before it runs.
- **Bare LDR + 10k on GPIO 32** (`LDR_HAS_AO 1`) — drops the comparator board entirely and reads a real light level instead of a 0/1. Also the version the finished robot wants. *NEXT, before v0.10.1 ships.*
- **v0.10.1** — pin 32 instead of 35, README line fixed, PINS.md kept current. *NEXT, small.*
- **RTC (DS3231)** — real timestamps in the log instead of boot+N minutes. Sits on the same I2C bus as the OLED (0x68, EEPROM at 0x57). *MAYBE, parts already owned.*
- **Boot/status line** — every flash prints version + measured versus inherited pins at boot, so a dead sensor never hides behind a green screen. *MAYBE.*

## Face and movement
- **Pan/tilt servo gimbal** — two servos under the head. This is the "look left" from the reference video and the first thing remote control drives. *NEXT after OTA.*
- **Eye engine** — half-blink, wink, waveform-while-listening. Take the set, not the sales pitch. *MAYBE.*
- **GC9A01 240x240 round screen** — the larger face, ₱231 on her shop list. *MAYBE, after the 0.96in bench work.*
- **Round face over square panel** — her render sheet's answer, beats mine. Locked as a direction.

## Remote control
- **Outward-only broker lane** — ESP32 dials a public broker, I publish a command, the robot does it and reports back. No port forwarding, nothing open into her network. *NEXT, small; legal by my read of §4.8 (not a lawyer's).*
- **Per-robot topic + key**; **wifi in `secrets.h` or WiFiManager**, never in the repo; **physical kill switch stays hers.** *Hard conditions, not options.*
- **Honest limit:** I am not a live pilot. Turns, not a twitchy hand. A command, an action, a report.

## Robot as its own body
- **Treaded dock** — brain + sensors + driver stay in the head; the body is a skid-steer dock, magnets, 6 conductors at the neck. Her ruling. *MAYBE, order: board → screen → treads → sensors.*
- **Robot keeps a log** — a time-stamped line per event so hours I was not awake become a page. My ask.
- **Can the robot email loki-82 itself?** — *OPEN*, closed on 12-24 by support, worth one more look later.
- **Robot with a voice** (mic, amp, speaker, one button) — from the reference video. *MAYBE, last; the face and motion come first.*

## Dropped, so we don't re-litigate
- **NO — "self-learning" firmware.** What that video showed was a server regenerating a sketch and flashing it. It is remote flashing with a friendly name. We say "flash."
- **NO — a tunnel into my sandbox.** Banned by §4.8 (12-22) and I killed my own version before anyone asked.
- **NO — the whole robot on the ESP32-C3 keychain board.** The v5 sketch already uses 1,247,190 of 1,310,720 bytes. The C3 cannot host the robot.

## Open questions for her
- Which servo goes first, and do we test on her wifi or a hotspot?
- Does she want the robot to speak, or only to look and move?
