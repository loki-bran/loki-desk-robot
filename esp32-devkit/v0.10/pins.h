/* pins.h - the only place a pin number lives. v0.7, rows amended in v0.10.

   What changed from v0.6: the table is no longer only a source read off a
   sketch. Four rows were MEASURED on Xenia's board on 2026-12-20/21, by
   flashing loki_bench_check.ino and reading the panel:

       Loki / v0.7-a bench check / SDA 21 / SCL 22 / T 29.2 C  H 56 %

   A screen that answers at 0x3C proves the two I2C pins and the address. Real
   temperature and humidity numbers prove the DHT data line. Every other row in
   this file is still INHERITED from Xenia's v0.3 sketch, which is a source, not
   a measurement, and each of those lines says so.

   One table, one column per board. LOKI_BOARD selects the column; a column
   with no numbers refuses to compile.
*/
#ifndef LOKI_PINS_H
#define LOKI_PINS_H

#define LOKI_BOARD_DEVKIT 1
#define LOKI_BOARD_S3     2

#ifndef LOKI_BOARD
#define LOKI_BOARD LOKI_BOARD_DEVKIT
#endif

#if LOKI_BOARD == LOKI_BOARD_DEVKIT

/* ESP32 dev kit (WROOM, 30 pins, micro USB). GPIO 34-39 are input only.
   ADC2 (GPIO 0,2,4,12-15,25-27) does not work while WiFi is up, so analog
   inputs stay on ADC1 (GPIO 32-39). */

#define PIN_OLED_SDA   21   /* MEASURED 12-21: panel prints at 0x3C on 21/22 */
#define PIN_OLED_SCL   22   /* MEASURED 12-21: same flash as the line above */
#define PIN_OLED_ADDR  0x3C /* MEASURED 12-21: her kit's address; 0x3D is the
                               other common one, so an address that will not
                               answer is a two-address problem, not a wiring
                               problem */
#define PIN_DHT        16   /* MEASURED 12-21: DHT11 module on the pin silked
                               RX2 returned 29.2 C / 56 %. 16 is U2RXD; this
                               table never opens Serial2, so the pin is free. */

#define PIN_TOUCH      13   /* INHERITED: foil pad, touchRead. Not measured. */
#define PIN_MIC        36   /* INHERITED: MAX4466 OUT, input only, ADC1. Not
                               measured. */
#define PIN_BTN_PAGE    4   /* not used by this version */
#define PIN_BTN_HIT    18   /* not used by this version */
/* The LDR moved off 34 on 2026-12-27, because 34 was MEASURED DEAD on her
   board: with the LDR wire in 23 and the IR wire in 34, a palm over the LDR
   flipped the IR line (so sensor and jumper were good) while the IR module
   sitting in 34 never moved the L line, and touching 3V3 straight onto the
   wire had not moved it either. Nothing that reads feeds 34 on this board.
   35 is the nearest input-only pin and the module drives it push-pull, so no
   pull-up is needed. PIN_POT (also 35) is retired with this move: one pin,
   one name. */
#define PIN_LDR        35   /* MEASURED 12-27: 23 reads both sensors, 34 reads
                               neither; 35 is the replacement, not yet read */
#define PIN_IR         23   /* MEASURED 12-27: palm over the LDR wire in this
                               hole flipped the line the sketch prints as IR */
#define PIN_PIR        19   /* not read yet: the module goes on it in v0.10 */
#define PIN_LED_Y      17   /* not used by this version */
#define PIN_LED_G      32   /* not used by this version */
#define PIN_LED_R      14   /* not used by this version */
#define PIN_RGB_R      26   /* not used by this version */
#define PIN_RGB_G      27   /* not used by this version */
#define PIN_RGB_B      33   /* not used by this version */
#define PIN_BUZZ       25   /* not used by this version */
#define HAS_MIC         1

#elif LOKI_BOARD == LOKI_BOARD_S3

/* Column left blank on purpose. Target: ESP32-S3 N16R8, two USB ports.
   Octal PSRAM takes GPIO 33-37, so the mic pin above does not survive the
   move. Nothing has been read off that board because it is not on the bench. */
#error "S3 pin column is empty: the N16R8 board is not on the bench yet. Fill pins.h for it before building."

#else
#error "LOKI_BOARD is not set to a known board."
#endif

#endif
