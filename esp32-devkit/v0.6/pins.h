/* pins.h - the only place a pin number lives.

   One table, one column per board. Nothing else in v0.6 may contain a pin
   number, so a rewire is an edit here and a reflash, never a hunt.

   LOKI_BOARD is the column. Select it before compiling; the sketch refuses to
   build on a column that has no numbers yet.

   Where the dev-kit column comes from: the pin block at the top of Xenia's
   v0.3 sketch, committed as esp32-devkit/v0.3/loki_v3.ino. That is the only
   pin set that has been written beside a board she owns. It is a source, not
   a measurement: nothing here claims a wire is on a pin.
*/
#ifndef LOKI_PINS_H
#define LOKI_PINS_H

#define LOKI_BOARD_DEVKIT 1
#define LOKI_BOARD_S3     2

#ifndef LOKI_BOARD
#define LOKI_BOARD LOKI_BOARD_DEVKIT
#endif

#if LOKI_BOARD == LOKI_BOARD_DEVKIT

/* ESP32 dev kit (WROOM, 30 pins, micro USB). GPIO 34-39 are input only,
   which is what an analog sensor wants. ADC2 (GPIO 0,2,4,12-15,25-27) does
   not work while WiFi is up, so analog inputs stay on ADC1 (GPIO 32-39). */
#define PIN_OLED_SDA   21
#define PIN_OLED_SCL   22
#define PIN_OLED_ADDR  0x3C
#define PIN_BTN_PAGE    4   /* not used by this version */
#define PIN_BTN_HIT    18   /* not used by this version */
#define PIN_LDR        34   /* input only; not used by this version */
#define PIN_POT        35   /* input only; not used by this version */
#define PIN_TOUCH      13   /* foil pad, touchRead */
#define PIN_DHT        16   /* not used by this version */
#define PIN_IR         23   /* not used by this version */
#define PIN_PIR        19
#define PIN_LED_Y      17   /* not used by this version */
#define PIN_LED_G      32   /* not used by this version */
#define PIN_LED_R      14   /* not used by this version */
#define PIN_RGB_R      26   /* not used by this version */
#define PIN_RGB_G      27   /* not used by this version */
#define PIN_RGB_B      33   /* not used by this version */
#define PIN_BUZZ       25   /* not used by this version */
#define PIN_MIC        36   /* MAX4466 OUT, input only, ADC1.
                               v0.5 put the mic on 34, which v0.3 gives to the
                               LDR; 36 is the free ADC1 input-only pin. */
#define HAS_MIC         1

#elif LOKI_BOARD == LOKI_BOARD_S3

/* Column left blank on purpose.
   Target board: ESP32-S3 N16R8, two USB ports. Octal PSRAM takes GPIO 33-37,
   so the mic pin above does not survive the move, and nothing else has been
   read off a board because the board is not on the bench yet. Fill this block
   from the board itself, one line at a time, and delete this #error. */
#error "S3 pin column is empty: the N16R8 board is not on the bench yet. Fill pins.h for it before building."

#else
#error "LOKI_BOARD is not set to a known board."
#endif

#endif
