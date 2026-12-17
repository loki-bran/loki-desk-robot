/* loki_face.ino - ESP32 brain for the desk robot.
   Wiring assumed:
     OLED SSD1306 128x64  I2C  SDA 21 / SCL 22   addr 0x3C
     PIR                  GPIO 27
     touch pad (foil)     GPIO 4   (touchRead)
     mic OUT (MAX4466)    GPIO 34  (analog, optional: leave unconnected)
     DS3231 RTC           I2C, same bus (optional)
   Serial 115200 prints one JSON object per event, one per line.

   The learning core lives in loki_brain.h. This file only does plumbing:
   sensors in, face out, weights and boot count in NVS.
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <esp_system.h>
#include "loki_brain.h"

#define PIN_PIR   27
#define PIN_TOUCH  4
#define PIN_MIC   34
#define HAS_MIC    1

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;
LokiBrain brain;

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

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(PIN_PIR, INPUT);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.printf("LOKI IS AWAKE\nboot #%lu\n", bootCount);
  oled.display();

  lb_reset(&brain, LB_LEARN_SPIKE);   // never LB_LEARN_BUG in a shipped build
  loadWeights();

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
  if (hand) in[LB_IN_PET] = 1.0f;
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
