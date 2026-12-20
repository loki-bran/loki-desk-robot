/* loki_face.ino - ESP32 brain for the desk robot, v0.8.
   v0.6's face, moved onto the measured pin table of v0.7.

   Every pin number is in pins.h. This file has none, on purpose: a rewire is
   an edit there and a reflash, never a hunt through the sketch.

   Two things v0.6 did not do, and this file does:
   1. It asks the panel whether anything answered before it says the panel is
      up. Adafruit_SSD1306::begin() returns true whenever the display buffer
      was allocated, so a module sitting at 0x3D printed "OLED up at 0x3C" and
      stayed black. i2cPresent() below ACKs the address, which is a real
      question with a real answer.
   2. The boot line prints the pins it is using, built from the macros, so the
      screen cannot name a pin the code did not try.

   Serial 115200 prints one JSON object per event, one per line.
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <esp_system.h>
#include "pins.h"
#include "loki_brain.h"

#define LOKI_VERSION "0.8"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;
LokiBrain brain;

bool haveOled = false;            // set once, in setup(); false = headless

unsigned long bootCount = 0;
unsigned long lastStep = 0;
unsigned long lastFacePrint = 0;
int lastFace = -1;
int lastSay = -1;                 // per-phrase cooldown: do not repeat a line
unsigned long lastSayMs = 0;

static const char *faceName(int f) {
  switch (f) {
    case LB_HAPPY:   return "happy";
    case LB_CURIOUS: return "curious";
    case LB_CLINGY:  return "clingy";
    case LB_EXCITED: return "excited";
    case LB_SLEEPY:  return "sleepy";
    default:         return "idle";
  }
}

static void say(int f) {
  if (f == lastSay && millis() - lastSayMs < 20000) return;
  lastSay = f;
  lastSayMs = millis();
  Serial.printf("{\"t\":%lu,\"type\":\"say\",\"payload\":{\"mood\":\"%s\"}}\n",
                millis(), faceName(f));
}

/* ten faces from Xenia's V5 sheet: eyes + mouth only, 128x64 */
static void drawFace(int f) {
  if (!haveOled) return;                  // headless: the log still runs
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  switch (f) {
    case LB_HAPPY:                      // ^ ^  and a small smile
      oled.drawLine(28, 26, 36, 18, SSD1306_WHITE);
      oled.drawLine(36, 18, 44, 26, SSD1306_WHITE);
      oled.drawLine(84, 26, 92, 18, SSD1306_WHITE);
      oled.drawLine(92, 18, 100, 26, SSD1306_WHITE);
      oled.drawCircleHelper(64, 40, 12, 0x0C, SSD1306_WHITE);
      break;
    case LB_CURIOUS:                    // one eye round, one squint, tilt line
      oled.drawCircle(36, 24, 7, SSD1306_WHITE);
      oled.drawLine(84, 26, 100, 20, SSD1306_WHITE);
      oled.drawCircle(64, 44, 3, SSD1306_WHITE);
      break;
    case LB_CLINGY:                     // big eyes, small mouth, closer set
      oled.fillCircle(36, 24, 9, SSD1306_WHITE);
      oled.fillCircle(92, 24, 9, SSD1306_WHITE);
      oled.drawCircle(64, 46, 4, SSD1306_WHITE);
      break;
    case LB_EXCITED:                    // wide, two up-ticks
      oled.drawTriangle(30, 28, 38, 14, 46, 28, SSD1306_WHITE);
      oled.drawTriangle(82, 28, 90, 14, 98, 28, SSD1306_WHITE);
      oled.drawLine(50, 44, 78, 44, SSD1306_WHITE);
      break;
    case LB_SLEEPY:                     // closed lines, slow
      oled.drawLine(28, 24, 44, 24, SSD1306_WHITE);
      oled.drawLine(84, 24, 100, 24, SSD1306_WHITE);
      oled.drawLine(56, 44, 72, 44, SSD1306_WHITE);
      break;
    default:
      oled.setCursor(44, 28); oled.print("...");
  }
  oled.display();
}

static void loadWeights() {
  prefs.begin("loki", false);
  bootCount = prefs.getULong("boots", 0) + 1;
  prefs.putULong("boots", bootCount);
  size_t n = prefs.getBytes("w", brain.w, sizeof(brain.w));
  if (n != sizeof(brain.w)) lb_seed_weights(&brain);
  else Serial.printf("{\"t\":%lu,\"type\":\"weights\",\"payload\":{\"loaded\":1}}\n", millis());
  prefs.end();
}

static void saveWeights() {
  prefs.begin("loki", false);
  prefs.putBytes("w", brain.w, sizeof(brain.w));
  prefs.end();
}

/* Does anything on the bus answer at this address?
   endTransmission() returns 0 only when the device ACKs. This is the check
   Adafruit_SSD1306::begin() does not make. */
static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  delay(50);                              // let the panel's controller wake up
  pinMode(PIN_PIR, INPUT);

  haveOled = i2cPresent(PIN_OLED_ADDR);
  if (haveOled) haveOled = oled.begin(SSD1306_SWITCHCAPVCC, PIN_OLED_ADDR);

  /* the pins the code is actually using, printed from the macros */
  Serial.printf("{\"t\":0,\"type\":\"pins\",\"payload\":{\"version\":\"%s\","
                "\"sda\":%d,\"scl\":%d,\"addr\":%d,\"oled\":%d}}\n",
                LOKI_VERSION, PIN_OLED_SDA, PIN_OLED_SCL, PIN_OLED_ADDR,
                haveOled ? 1 : 0);
  if (!haveOled) {
    Serial.printf("OLED: no answer at 0x%02X. Check SDA %d, SCL %d, 3V3, GND. "
                  "The other common address is 0x3D.\n",
                  PIN_OLED_ADDR, PIN_OLED_SDA, PIN_OLED_SCL);
    Serial.println("running headless: the log still works, the face does not draw.");
  }

  lb_reset(&brain, LB_LEARN_SPIKE);   // never LB_LEARN_BUG in a shipped build
  lb_hab(&brain, LB_HAB_ON);          // v0.6: repeat input gets quieter
  loadWeights();

  if (haveOled) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.printf("LOKI IS AWAKE\nboot #%lu\n", bootCount);
    oled.display();
  }

  /* reset reason tells three different stories; log which one it was */
  Serial.printf("{\"t\":0,\"type\":\"boot\",\"payload\":{\"boots\":%lu,\"reason\":\"%s\"}}\n",
                bootCount,
                esp_reset_reason() == ESP_RST_POWERON  ? "power_on" :
                esp_reset_reason() == ESP_RST_BROWNOUT ? "brownout" :
                esp_reset_reason() == ESP_RST_PANIC    ? "panic" : "other");
}

void loop() {
  if (millis() - lastStep < LB_DT_MS) return;
  lastStep = millis();

  float in[LB_N_IN] = { 0, 0, 0 };

  /* touch: the pad is a held contact, so it is a level, not an edge */
  int tv = touchRead(PIN_TOUCH);
  bool hand = tv < 40;                     // calibrate on the bench, print tv once
  if (hand) in[LB_IN_SCRITCH] = 1.0f;
  if (digitalRead(PIN_PIR) == HIGH || hand) { in[LB_IN_NEAR] = 1.0f; brain.quietMs = 0; }
  else if (brain.quietMs < 600000) brain.quietMs += LB_DT_MS;

#if HAS_MIC
  /* loud is a level, and what matters is how fast it rises */
  static int loudBase = 0;
  int raw = analogRead(PIN_MIC);
  loudBase += (raw - loudBase) >> 4;       // slow follower = the room
  if (raw - loudBase > 600) in[LB_IN_LOUD] = 1.0f;
#endif

  lb_step(&brain, in);

  if (brain.face != lastFace) {
    lastFace = brain.face;
    drawFace(brain.face);
    say(brain.face);
  }

  /* weights to NVS occasionally, not every loop */
  static unsigned long lastSave = 0;
  if (millis() - lastSave > 30000) { lastSave = millis(); saveWeights(); }
}
