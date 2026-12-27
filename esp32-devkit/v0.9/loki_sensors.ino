/* loki_sensors.ino - ESP32 brain for the desk robot, v0.9.
   Three more inputs on the same measured table, so the bench stops being one
   sensor deep: the DHT (already proven), the LDR module and the IR obstacle
   module. The face is NOT in this sketch. v0.8 stays flashed and untouched as
   the fallback; this is a separate sketch folder.

   Every pin number lives in pins.h. This file has none, on purpose.

   Read this before flashing, because it decides what you will see:

   1. LDR. Xenia's blue MH-series board has VCC / GND / DO only. The comparator
      and the blue pot decide light-or-dark on the board; the pin only ever
      gets a 0 or a 1. So there is no "threshold in the code" for it - the pot
      is the threshold. Turn the pot until the DO line flips when you cover the
      sensor with your hand, and the sketch will print the flip. If a bare LDR
      with a resistor is ever wired to the same pin instead, set LDR_HAS_AO to
      1 below and the sketch reads a real level against LDR_DARK_LEVEL.

   2. IR. Same story: LM393 comparator, blue pot sets the range, OUT is a logic
      level. On these boards OUT is LOW when something is in front of it. That
      is typical, not measured on our module, so the sketch prints the raw
      level either way and labels which way it read it.

   3. PIR. PIN_PIR was already declared in pins.h and never used. Output HIGH
      while it senses movement. It needs ~30 s after power-up before it settles,
      so the first reads will lie.

   Serial 115200 prints one JSON object per second, one per line:
     {"t":...,"type":"sensors","payload":{...}}

   Libraries: Adafruit DHT sensor library (needs Adafruit Unified Sensor). The
   OLED library was already installed for v0.8.
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <stdarg.h>
#include <math.h>
#include "pins.h"

#define LOKI_VERSION "0.9"

/* her kit's light board has a digital output only; flip to 0 for a bare LDR */
#define LDR_HAS_AO      0
#define LDR_DARK_LEVEL  1500      /* ADC counts, only used when LDR_HAS_AO is 1 */

/* DHT11 will not be read faster than 1 Hz, and it answers the first read after
   a cold start with NAN. The loop is 1 s, so one read per pass. */
#define SENSOR_MS 1000

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
DHT dht(PIN_DHT, DHT11);

bool haveOled = false;
bool dhtOk = false;               /* false after three NAN temperatures */
int  nanRun = 0;
unsigned long reads = 0;
float lastC = 0.0f, lastH = 0.0f;

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

/* one line of the panel; the log carries the same values */
static void line(int row, const char *fmt, ...) {
  if (!haveOled) return;
  char buf[24];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  oled.setCursor(0, row * 8);
  oled.print(buf);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  delay(50);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_IR, INPUT);

  haveOled = i2cPresent(PIN_OLED_ADDR);
  if (haveOled) haveOled = oled.begin(SSD1306_SWITCHCAPVCC, PIN_OLED_ADDR);
  dht.begin();

  Serial.printf("{\"t\":0,\"type\":\"pins\",\"payload\":{\"version\":\"%s\","
                "\"sda\":%d,\"scl\":%d,\"addr\":%d,\"oled\":%d,"
                "\"dht\":%d,\"ldr\":%d,\"ir\":%d,\"pir\":%d,"
                "\"ldr_ao\":%d}}\n",
                LOKI_VERSION, PIN_OLED_SDA, PIN_OLED_SCL, PIN_OLED_ADDR,
                haveOled ? 1 : 0, PIN_DHT, PIN_LDR, PIN_IR, PIN_PIR,
                LDR_HAS_AO);
  if (!haveOled) {
    Serial.printf("OLED: no answer at 0x%02X. Check SDA %d, SCL %d, 3V3, GND. "
                  "The other common address is 0x3D.\n",
                  PIN_OLED_ADDR, PIN_OLED_SDA, PIN_OLED_SCL);
    Serial.println("running headless: the log still works, the panel does not.");
  }

  if (haveOled) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    line(0, "LOKI SENSORS %s", LOKI_VERSION);
    line(1, "warming up 30s");
    line(2, "PIR lies until then");
    oled.display();
  }
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last < SENSOR_MS) return;
  last = millis();
  reads++;

  float c = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(c) || isnan(h)) {
    if (++nanRun >= 3) dhtOk = false;
  } else {
    nanRun = 0;
    dhtOk = true;
    lastC = c;
    lastH = h;
  }

  bool ldrDark;
  int ldrRaw;
#if LDR_HAS_AO
  ldrRaw = analogRead(PIN_LDR);
  ldrDark = ldrRaw < LDR_DARK_LEVEL;
#else
  /* DO-only board: the pot decides, we only report the level */
  ldrRaw = digitalRead(PIN_LDR);
  ldrDark = ldrRaw == HIGH;     /* MH-series boards drive DO high in the dark */
#endif

  bool irOut = digitalRead(PIN_IR) == HIGH;
  bool irNear = !irOut;         /* LM393 boards pull OUT low on a detection */
  bool motion = digitalRead(PIN_PIR) == HIGH;

  int up = (dhtOk ? 1 : 0) + 1 + 1;   /* dht, ldr, ir - PIR is reported, not scored */

  Serial.printf("{\"t\":%lu,\"type\":\"sensors\",\"payload\":{"
                "\"n\":%lu,\"dht_ok\":%d,\"c\":",
                millis(), reads, dhtOk ? 1 : 0);
  if (dhtOk) Serial.printf("%.1f,\"h\":%.0f,", lastC, lastH);
  else       Serial.print((const char*)"-999,\"h\":-999,");
  Serial.printf("\"ldr_raw\":%d,\"ldr_dark\":%d,\"ir_out\":%d,\"ir_near\":%d,"
                "\"pir\":%d}}\n",
                ldrRaw, ldrDark ? 1 : 0, irOut ? 1 : 0, irNear ? 1 : 0,
                motion ? 1 : 0);

  if (haveOled) {
    oled.clearDisplay();
    line(0, "LOKI SENSORS %s", LOKI_VERSION);
    if (dhtOk) line(1, "T %.1fC  H %.0f%%", lastC, lastH);
    else       line(1, "DHT no answer");
    line(2, "LDR %-5s d=%d", ldrDark ? "DARK" : "LIGHT", ldrRaw);
    line(3, "IR  %-5s o=%d", irNear ? "NEAR" : "clear", irOut ? 1 : 0);
    line(4, "PIR %-6s   ", motion ? "MOVING" : "quiet");
    line(5, "------------");
    line(6, "%d/3 up  n=%lu", up, reads);
    line(7, "pots set LDR+IR");
    oled.display();
  }
}
