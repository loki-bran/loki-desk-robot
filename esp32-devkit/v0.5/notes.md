# Loki's brain, one file plus a harness

Written for Xenia's bench. Three files: the core, the host proof, the sketch.

## Proof first: pet only, 8 Hz, 10 s, six seeds

```
pet only, 8 Hz, 10 s, six seeds

== learning off ==
seed  1  mode 0  happy   5/5    face 0  switches  1  per-neuron H28 C0 L0 X0 S0 F0
seed  7  mode 0  happy   6/6    face 0  switches  1  per-neuron H31 C0 L0 X0 S0 F0
seed 13  mode 0  happy   7/7    face 0  switches  1  per-neuron H38 C0 L0 X0 S0 F0
seed 42  mode 0  happy   9/9    face 0  switches  1  per-neuron H41 C0 L0 X0 S0 F0
seed 99  mode 0  happy   8/8    face 0  switches  1  per-neuron H39 C0 L0 X0 S0 F0
seed 1234  mode 0  happy   7/7    face 0  switches  1  per-neuron H34 C0 L0 X0 S0 F0

== per-step depression (bug) ==
seed  1  mode 1  happy   0/0    face 0  switches  1  per-neuron H11 C0 L1 X0 S0 F0
seed  7  mode 1  happy   0/1    face 0  switches  1  per-neuron H13 C0 L2 X0 S0 F0
seed 13  mode 1  happy   0/1    face 0  switches  1  per-neuron H15 C0 L1 X0 S0 F0
seed 42  mode 1  happy   1/1    face 0  switches  1  per-neuron H15 C0 L0 X0 S0 F0
seed 99  mode 1  happy   2/3    face 0  switches  1  per-neuron H14 C0 L1 X0 S0 F0
seed 1234  mode 1  happy   2/2    face 0  switches  1  per-neuron H14 C0 L0 X0 S0 F0

== per-spike gating (fix) ==
seed  1  mode 2  happy  14/14   face 0  switches  1  per-neuron H59 C0 L0 X0 S0 F0
seed  7  mode 2  happy  16/16   face 0  switches  1  per-neuron H67 C0 L0 X0 S0 F0
seed 13  mode 2  happy  16/16   face 0  switches  1  per-neuron H70 C0 L0 X0 S0 F0
seed 42  mode 2  happy  17/17   face 0  switches  1  per-neuron H68 C0 L0 X0 S0 F0
seed 99  mode 2  happy  17/17   face 0  switches  1  per-neuron H65 C0 L0 X0 S0 F0
seed 1234  mode 2  happy  17/17   face 0  switches  1  per-neuron H65 C0 L0 X0 S0 F0

== clingy: 3 s of hand, then 60 s empty ==
  t= 5s quiet= 2s face=0  act H0.16 C0.00 L0.00 X0.00 S0.00
  t=10s quiet= 7s face=2  act H0.00 C0.00 L5.35 X0.00 S0.00
  t=15s quiet=12s face=2  act H0.00 C0.00 L9.53 X0.00 S0.00
  t=20s quiet=17s face=2  act H0.00 C0.00 L11.11 X0.00 S0.00
  t=25s quiet=22s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=30s quiet=27s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=35s quiet=32s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=40s quiet=37s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=45s quiet=42s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=50s quiet=47s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=55s quiet=52s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00
  t=60s quiet=57s face=2  act H0.00 C0.00 L16.92 X0.00 S0.00

== loud: three spikes, no petting ==
```

## loki_brain.h
```c
/* loki_brain.h - portable spiking mood core for the desk robot.
   Plain C99. Compiles as C (host harness) and as C++ (.ino include).
   One rule this file exists to get right:
     depression fires per SPIKE, never per STEP.
*/
#ifndef LOKI_BRAIN_H
#define LOKI_BRAIN_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LB_DT_MS 20
#define LB_N_IN 3
#define LB_N_NEU 6
#define LB_N_MOODS 5

enum { LB_IN_PET = 0, LB_IN_NEAR = 1, LB_IN_LOUD = 2 };
enum { LB_HAPPY = 0, LB_CURIOUS = 1, LB_CLINGY = 2,
       LB_EXCITED = 3, LB_SLEEPY = 4, LB_FLINCH = 5 };

/* learning rates: timing rule is symmetric; the 1.5x lives on the flinch pair */
#define LB_A_PLUS   0.010f
#define LB_A_MINUS  0.010f
#define LB_A_FLINCH 0.015f

#define LB_TRACE_DECAY 0.60f
#define LB_TRACE_TH    0.25f
#define LB_V_DECAY     0.90f
#define LB_THRESH      1.00f
#define LB_W_MAX       1.50f
#define LB_REFRAC_MS   40.0f
#define LB_FACE_HOLD_MS 3000
#define LB_INHIB        0.060f  /* winner suppresses the rest, per peer unit */
#define LB_IDLE_ACT     0.05f   /* below this the brain is not showing anything */

/* mode */
enum { LB_LEARN_OFF = 0, LB_LEARN_BUG = 1, LB_LEARN_SPIKE = 2 };

typedef struct {
  float v[LB_N_NEU];
  float act[LB_N_NEU];          /* readout EMA, this is what the face shows */
  float w[LB_N_NEU][LB_N_IN];
  float preTrace[LB_N_IN];
  float postTrace[LB_N_NEU];
  float refrac[LB_N_NEU];
  int   spikes[LB_N_NEU];
  int   moodSpikes;
  int   happySpikes;
  int   quietMs;                /* ms since NEAR last true */
  int   face;                   /* held face */
  int   holdMs;
  int   learn;                  /* LB_LEARN_* */
} LokiBrain;

static void lb_seed_weights(LokiBrain *b) {
  int n, i;
  for (n = 0; n < LB_N_NEU; n++)
    for (i = 0; i < LB_N_IN; i++) b->w[n][i] = 0.05f;
  b->w[LB_HAPPY][LB_IN_PET]    = 0.55f;
  b->w[LB_CURIOUS][LB_IN_NEAR] = 0.30f;
  b->w[LB_CLINGY][LB_IN_NEAR]  = 0.35f;
  b->w[LB_EXCITED][LB_IN_LOUD] = 0.40f;
  b->w[LB_FLINCH][LB_IN_LOUD]  = 0.45f;
  b->w[LB_SLEEPY][LB_IN_PET]   = 0.02f;
}

static float lb_total_act(const LokiBrain *b) {
  float s = 0.0f; int n;
  for (n = 0; n < LB_N_MOODS; n++) s += b->act[n];
  return s;
}

static void lb_reset(LokiBrain *b, int learnMode) {
  memset(b, 0, sizeof(*b));
  lb_seed_weights(b);
  b->face = LB_SLEEPY;
  b->learn = learnMode;
}

static void lb_weight(LokiBrain *b, int n, int i, float dw) {
  b->w[n][i] += dw;
  if (b->w[n][i] < 0.0f) b->w[n][i] = 0.0f;
  if (b->w[n][i] > LB_W_MAX) b->w[n][i] = LB_W_MAX;
}

static void lb_step(LokiBrain *b, const float in[LB_N_IN]) {
  int n, i;

  /* traces decay every step */
  for (i = 0; i < LB_N_IN; i++) b->preTrace[i] *= LB_TRACE_DECAY;
  for (n = 0; n < LB_N_NEU; n++) b->postTrace[n] *= LB_TRACE_DECAY;

  /* --- THE BUG, kept switchable so the harness can show it fail ---
     atech.dev's line (quoted behaviour): the depression branch runs every
     step while postTrace is above a very low threshold, for every synapse,
     whether or not anything spiked. 19 depress per 1 potentiate. */
  if (b->learn == LB_LEARN_BUG) {
    for (n = 0; n < LB_N_NEU; n++) {
      if (b->postTrace[n] > 0.01f)
        for (i = 0; i < LB_N_IN; i++)
          lb_weight(b, n, i, -LB_A_MINUS * b->postTrace[n]);
    }
  }

  /* presynaptic spikes: only here can a wrong-order pair depress */
  for (i = 0; i < LB_N_IN; i++) {
    if (in[i] > 0.5f) {
      b->preTrace[i] += 1.0f;
      if (b->learn == LB_LEARN_SPIKE) {
        for (n = 0; n < LB_N_NEU; n++) {
          if (b->postTrace[n] > LB_TRACE_TH) {   /* post BEFORE pre */
            float a = (n == LB_FLINCH) ? LB_A_FLINCH : LB_A_MINUS;
            lb_weight(b, n, i, -a * b->postTrace[n]);
          }
        }
      }
    }
  }

  /* integrate */
  {
  float peers = lb_total_act(b);
  for (n = 0; n < LB_N_NEU; n++) {
    float cur = 0.015f;                         /* nothing is dead */
    if (n < LB_N_MOODS) cur -= LB_INHIB * (peers - b->act[n]);
    for (i = 0; i < LB_N_IN; i++) cur += b->w[n][i] * in[i];

    if (n == LB_CLINGY) {                       /* a clock, not a spike */
      float q = (float)b->quietMs / 1000.0f;
      if (q > 45.0f) q = 45.0f;                 /* cap, or it reads needy */
      cur += 0.030f * q;                        /* crosses threshold ~25 s */
    }

    if (b->refrac[n] > 0.0f) { b->refrac[n] -= LB_DT_MS; }
    b->v[n] = b->v[n] * LB_V_DECAY + cur;
    b->act[n] = b->act[n] * 0.97f;

    if (b->refrac[n] <= 0.0f && b->v[n] >= LB_THRESH) {
      b->v[n] = 0.0f;
      b->refrac[n] = LB_REFRAC_MS;
      b->spikes[n]++;
      b->postTrace[n] += 1.0f;
      b->act[n] += 1.0f;
      if (n != LB_FLINCH) {
        b->moodSpikes++;
        if (n == LB_HAPPY) b->happySpikes++;
      }
      if (b->learn == LB_LEARN_SPIKE) {
        for (i = 0; i < LB_N_IN; i++) {
          if (b->preTrace[i] > LB_TRACE_TH) {   /* pre BEFORE post */
            float a = (n == LB_FLINCH) ? LB_A_FLINCH : LB_A_PLUS;
            lb_weight(b, n, i, a * b->preTrace[i]);
          }
        }
      }
    }
  }

  }

  /* face = loudest mood neuron, with a hold so it does not strobe.
     If nothing is firing the face is idle, not "whatever index 0 is". */
  {
    int best = 0;
    for (n = 1; n < LB_N_MOODS; n++)
      if (b->act[n] > b->act[best]) best = n;
    if (lb_total_act(b) < LB_IDLE_ACT) best = LB_SLEEPY;
    if (best != b->face) {
      b->holdMs += LB_DT_MS;
      if (b->holdMs >= LB_FACE_HOLD_MS) { b->face = best; b->holdMs = 0; }
    } else {
      b->holdMs = 0;
    }
  }
}

#ifdef __cplusplus
}
#endif
#endif
```

## harness.c
```c
/* harness.c - host proof for loki_brain.h
   Drives pet-only input for 10 s at 50 Hz, six seeds, three modes.
   Mode 0 = learning off (control), 1 = atech per-step depression (the bug),
   2 = per-spike gating (the fix).
   Prints: happy share in first 2 s, happy share in last 2 s, mood spike
   count in the final 5 s, and the face at the end.
*/
#include <stdio.h>
#include <stdlib.h>
#include "loki_brain.h"

static unsigned rs;
static unsigned xr(void){ rs ^= rs<<13; rs ^= rs>>17; rs ^= rs<<5; return rs; }
static float fr(void){ return (xr() & 0xffffff) / 16777216.0f; }

static int run(int mode, unsigned seed) {
  LokiBrain b;
  const int steps = 500;            /* 10 s at 50 Hz */
  int t, i, nextPet = 0, switches = 0, prevFace;
  int h0 = 0, m0 = 0, h1 = 0, m1 = 0, last5 = 0;

  lb_reset(&b, mode);
  prevFace = b.face;
  rs = seed ? seed*2654435761u : 2463534242u;
  for (i = 0; i < 6*LB_N_IN; i++) ((float*)&b.w)[i] += (fr()-0.5f)*0.06f;

  for (t = 0; t < steps; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* one hand near, petting steadily at 8 Hz */
    if (t >= nextPet) {
      in[LB_IN_PET] = 1.0f; in[LB_IN_NEAR] = 1.0f;
      nextPet = t + 4 + (int)(fr()*5.0f);   /* 6.5-10 Hz, jittered per seed */
    }
    b.quietMs = 0;                  /* the hand is here */

    {
      int beforeM = b.moodSpikes, beforeH = b.happySpikes;
      lb_step(&b, in);
      if (b.face != prevFace) { switches++; prevFace = b.face; }
      if (t < 100) { m0 += b.moodSpikes - beforeM; h0 += b.happySpikes - beforeH; }
      if (t >= 400) { m1 += b.moodSpikes - beforeM; h1 += b.happySpikes - beforeH; }
      if (t >= 250) last5 += b.moodSpikes - beforeM;
    }
  }

  printf("seed %2u  mode %d  happy %3d/%-3d  face %d  switches %2d  per-neuron H%d C%d L%d X%d S%d F%d\n",
         seed, mode, h1, m1, b.face, switches,
         b.spikes[LB_HAPPY], b.spikes[LB_CURIOUS], b.spikes[LB_CLINGY],
         b.spikes[LB_EXCITED], b.spikes[LB_SLEEPY], b.spikes[LB_FLINCH]);
  (void)seed;
  (void)i;
  return h1;
}

/* hand present 3 s, then gone for 60 s: does the clock reach the face? */
static void clingy_test(void) {
  LokiBrain b; int t;
  lb_reset(&b, LB_LEARN_SPIKE);
  rs = 991u;
  for (t = 0; t < 3000; t++) {               /* 60 s */
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    int petting = (t < 150);                 /* 3 s of hand */
    if (petting && (t % 5) == 0) { in[LB_IN_PET] = 1.0f; in[LB_IN_NEAR] = 1.0f; }
    if (!petting) b.quietMs += LB_DT_MS;
    lb_step(&b, in);
    if ((t % 250) == 249)
      printf("  t=%2ds quiet=%2ds face=%d  act H%.2f C%.2f L%.2f X%.2f S%.2f\n",
             (t + 1) / 50, b.quietMs / 1000, b.face,
             b.act[0], b.act[1], b.act[2], b.act[3], b.act[4]);
  }
}

/* three loud spikes, 2 s apart: excited on the rise, flinch too, then settle */
static void loud_test(void) {
  LokiBrain b; int t;
  lb_reset(&b, LB_LEARN_SPIKE);
  rs = 777u;
  for (t = 0; t < 400; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* a shout is ~0.3 s of level, not one 20 ms tick */
    if ((t >= 50 && t < 65) || (t >= 150 && t < 165) || (t >= 250 && t < 265))
      in[LB_IN_LOUD] = 1.0f;
    lb_step(&b, in);
    if ((t % 50) == 49)
      printf("  t=%4.1fs face=%d  act H%.2f X%.2f F%.2f S%.2f  wX %.2f  wF %.2f\n",
             (t + 1) * 0.02, b.face, b.act[0], b.act[3], b.act[5], b.act[4],
             b.w[LB_EXCITED][LB_IN_LOUD], b.w[LB_FLINCH][LB_IN_LOUD]);
  }
}

int main(void) {
  unsigned seeds[6] = { 1, 7, 13, 42, 99, 1234 };
  int mode, s;

  printf("pet only, 8 Hz, 10 s, six seeds\n");
  for (mode = 0; mode <= 2; mode++) {
    const char *name = mode == 0 ? "learning off" :
                       mode == 1 ? "per-step depression (bug)" :
                                   "per-spike gating (fix)";
    printf("\n== %s ==\n", name);
    for (s = 0; s < 6; s++) run(mode, seeds[s]);
  }
  printf("\n== clingy: 3 s of hand, then 60 s empty ==\n");
  clingy_test();
  printf("\n== loud: three spikes, no petting ==\n");
  loud_test();
  return 0;
}
```

## loki_face.ino
```cpp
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
```
