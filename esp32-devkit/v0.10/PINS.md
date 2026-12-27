# Loki desk robot: wiring sheet
Sketch `loki_sensors.ino`, top line prints **0.10**. Board: the 30-pin WROOM dev kit, micro USB at the bottom.

Rule for taking it apart: unplug USB first. Nothing on this board minds being pulled while dark, but a live 5V rail touching a GPIO kills pins.

## Connections, module to board

| Module | Module pin | Board pin | Power | Evidence |
|---|---|---|---|---|
| OLED 0.96" | SDA | GPIO 21 | 3V3 + GND | MEASURED 12-21, answers at 0x3C |
| OLED 0.96" | SCL | GPIO 22 | | MEASURED 12-21 |
| DHT11 | DATA / OUT | GPIO 16 | 3V3 + GND | MEASURED 12-21, real T and H |
| IR obstacle (LM393) | OUT | GPIO 23 | 3V3 + GND | MEASURED 12-27, palm flips o |
| PIR HC-SR501 | OUT | GPIO 19 | **5V** + GND | working 12-27, walks 0 to 3 |
| LDR module (DO only) | DO | GPIO 35 | 3V3 + GND | UNPROVEN, reads 0 on 34 and 35 |
| touch | bare jumper wire | GPIO 13 | nothing | INHERITED, never tested |

## Which power holes

- **3V3**: the header hole silked 3V3, next to D15. Feeds OLED, DHT, IR, LDR.
- **GND**: any GND hole, the one beside D2 is handy. All five modules share one ground rail.
- **5V**: the hole at the USB end (silked VIN / 5V). PIR only. Nothing else on that rail.

Breadboard: one red rail for 3V3, one blue for GND, PIR's VCC run straight to the 5V pin so it never touches the 3V3 rail.

## Pins to leave alone

- **GPIO 34**: measured dead on this board on 12-27. A wire in 23 reads, the same wire in 34 does not.
- **GPIO 35**: read 0 as well on 12-27. Cause still open (the pin, or the LDR module's DO). It is where the sketch expects the LDR, so nothing else goes there.
- **GPIO 6 to 11**: internal flash. Never.
- **GPIO 0, 2, 12, 15**: boot straps. Avoid.

## The constants the sketch expects

```
PIN_OLED_SDA   21      PIN_IR    23
PIN_OLED_SCL   22      PIN_PIR   19
PIN_OLED_ADDR  0x3C    PIR_WIRED 1
PIN_DHT        16      PIR_WARMUP_MS 30000
PIN_LDR        35      LDR_HAS_AO 0   (DO board, not AO)
```

If a wire moves, change the matching line in `pins.h` and nothing else in the sketch.

## Putting it back together, in this order

1. OLED only. Power up. Top line must print `LOKI SENSORS 0.10` and the box must light. Nothing on the panel means check 21 and 22 are not swapped.
2. Add the DHT. Line 2 shows real numbers, not nan.
3. Add the IR. Wave a hand: o flips 1 to 0.
4. Add the PIR on 5V. Wait 30 seconds for warm-up, then walk.
5. LDR last, since it is the one with an open question.

## Still open from tonight

d stays 0 while the module's own LED moves, across two boards and three pins. Next session, two things, in this order:

1. **Open-DO test.** With the sketch running, jumper the LDR module's DO straight to 3V3. If d goes to 1, the pin and the code are fine and the fault is the wire or the module's output stage. If d stays 0, the pin path is the fault.
2. **Drop the module.** A bare LDR plus one 10k resistor into an analog pin (32 works, it is ADC1 and free). Set `LDR_HAS_AO 1` and it reports actual light level instead of a threshold someone set with a screwdriver. That is the version the robot wants anyway.
