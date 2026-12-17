// Loki v3: face + senses + spiking neurons with STDP + reactions + timestamped log
// Face base: Loki's v2 (filled ears, left-ear notch/scar/hoop, ear twitch, mouths).
// Board: ESP32 Dev Module
// Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library, Adafruit Unified Sensor
//
// PINS (see the wiring guide)
//   OLED SDA 21, SCL 22 | Button A (page) 4 | Button B (hit) 18
//   Photoresistor AO 34 | Pot 35 | Touch foil 13 | DHT11 16 | IR obstacle 23 | PIR 19 (VCC to VIN)
//   LEDs: yellow 17, green 32, red 14 | RGB R26 G27 B33 | passive buzzer 25
//
// SERIAL (115200)
//   p          live sensor and neuron values
//   d          print weights
//   l          print the log
//   s 0.3 0.1  set weights (one number per synapse) and save
//   r          reset weights
//   f 1..7     force a reaction to preview it: 1 happy 2 hurt 3 warm 4 bright 5 curious 6 sleepy 7 dizzy
//
// HOW IT LEARNS
//   Each sense feeds a leaky integrate-and-fire neuron. Two neurons are the "feelings": joy and fear.
//   Touch fires joy, a hit (button B) fires fear. "near" (a hand approaching the IR sensor) starts weak.
//   If near fires shortly BEFORE joy/fear is driven by touch/hit, that synapse strengthens (STDP).
//   If near fires shortly AFTER, it weakens. Once strong, near alone triggers joy/fear.

#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ======== EDIT THESE ========
const char* WIFI_SSID   = "YOUR_WIFI_NAME";
const char* WIFI_PASS   = "YOUR_WIFI_PASSWORD";
const char* API_TOKEN   = "choose-a-long-random-string";   // needed to read /log and /day
const char* WEBHOOK_URL = "";                              // leave empty to disable pushing
const long  UTC_OFFSET_SEC = 8 * 3600;                     // Philippines

// Flip each to true only AFTER wiring that part (an unwired input floats and causes ghost reactions)
const bool HAVE_POT   = false;
const bool HAVE_TOUCH = false;
const bool HAVE_LIGHT = false;
const bool HAVE_DHT   = false;
const bool HAVE_IR    = false;
const bool HAVE_PIR   = false;

const bool LIGHT_INVERT        = false;  // true if the light module reads HIGHER in the dark
const bool OBSTACLE_ACTIVE_LOW = true;   // most IR obstacle modules output LOW when something is near
const bool RGB_COMMON_ANODE    = false;  // true if the RGB LED's longest leg goes to 3V3
const bool SOUND_ON            = true;
const bool DEBUG_SPIKES        = true;   // print every spike to Serial
// ============================

// ---- pins ----
const int PIN_BTN_PAGE = 4,  PIN_BTN_HIT = 18;
const int PIN_LIGHT = 34, PIN_POT = 35, PIN_TOUCH = 13;
const int PIN_DHT = 16, PIN_IR = 23, PIN_PIR = 19;
const int PIN_LED_Y = 17, PIN_LED_G = 32, PIN_LED_R = 14;
const int PIN_R = 26, PIN_G = 27, PIN_B = 33;
const int PIN_BUZZ = 25;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Preferences prefs;
WebServer server(80);
DHT dht(PIN_DHT, DHT11);

// =====================================================================
// neurons
// =====================================================================
enum { N_BRIGHT, N_WARM, N_NEAR, N_TOUCH, N_MOTION, N_HIT, N_JOY, N_FEAR, N_COUNT };
const char* NEU_NAMES[N_COUNT] = {"bright", "warm", "near", "touch", "motion", "hit", "joy", "fear"};

const float TAU = 0.5f;            // membrane leak time constant (s)
const float THRESH = 1.0f;
const unsigned long REFRACT_MS = 150;

float vm[N_COUNT];
unsigned long lastSpike[N_COUNT];  // 0 = never
unsigned long prevSpike[N_COUNT];
unsigned long refractoryUntil[N_COUNT];

// ---- synapses learned with STDP: near -> joy, near -> fear ----
const int N_SYN = 2;
const char* SYN_NAMES[N_SYN] = {"near>joy", "near>fear"};
const float DEFAULT_W = 0.10f;
float weights[N_SYN];
unsigned long lastLearn[N_SYN];
bool weightsDirty = false;
unsigned long lastSave = 0;

const unsigned long STDP_WINDOW_MS = 3000;
const float STDP_TAU_MS = 1500.0f;
const float A_PLUS = 0.06f, A_MINUS = 0.03f;

// sensor tuning
const float K_BRIGHT = 20.0f, LIGHT_DEADBAND = 0.03f;
const float K_WARM = 4.0f,    WARM_DEADBAND = 0.3f;
const float TOUCH_DEADBAND = 0.15f;

// =====================================================================
// reactions and face
// =====================================================================
enum { R_IDLE, R_HAPPY, R_HURT, R_WARM, R_BRIGHT, R_CURIOUS, R_SLEEPY, R_DIZZY };
const char* REACT_NAMES[] = {"idle", "happy", "hurt", "warm", "bright", "curious", "sleepy", "dizzy"};
enum { E_NORMAL, E_HAPPY, E_SLEEPY, E_HURT, E_SQUINT, E_WIDE, E_DIZZY };
enum { M_SMIRK, M_SMILE, M_FLAT, M_FROWN, M_OH, M_WAVY };

int cur = R_IDLE;
unsigned long reactUntil = 0;
unsigned long lastActivity = 0;
const unsigned long SLEEP_AFTER_MS = 90000;

int lookX = 0, lookY = 0;
unsigned long nextBlink = 0, blinkEnd = 0, nextLook = 0;
int twitchL = 0, twitchR = 0;
unsigned long nextTwitch = 0, twitchEnd = 0;
int page = 0;   // 0 face, 1 log, 2 sense

// ---- glow colours per reaction (amber is the home colour) ----
struct Glow { uint8_t r, g, b; float level; };
const Glow GLOW[] = {
  {255, 110, 0, 0.35f},   // idle: amber
  {255, 140, 10, 0.95f},  // happy
  {255, 0, 0, 0.85f},     // hurt
  {255, 70, 0, 0.75f},    // warm
  {255, 200, 40, 0.85f},  // bright
  {255, 150, 0, 0.80f},   // curious
  {120, 30, 0, 0.20f},    // sleepy: dim ember
  {255, 110, 0, 0.80f}    // dizzy
};

// ---- sounds ----
struct Note { uint16_t f; uint16_t ms; };
const Note MEL_HAPPY[]   = {{880, 90}, {1175, 140}};
const Note MEL_HURT[]    = {{392, 110}, {294, 110}, {220, 220}};
const Note MEL_CURIOUS[] = {{988, 80}};
const Note MEL_WARM[]    = {{660, 160}};
const Note MEL_DIZZY[]   = {{523, 90}, {622, 90}, {466, 90}, {587, 90}, {440, 90}};
const Note* melPtr = nullptr;
uint8_t melLen = 0, melIdx = 0;
unsigned long melNext = 0;

// ---- spike LEDs ----
unsigned long ledUntil[3] = {0, 0, 0};   // yellow, green, red

// =====================================================================
// log
// =====================================================================
const int LOG_SIZE = 20;
struct LogEntry { char ts[24]; char tshort[10]; char msg[48]; };
LogEntry logBuf[LOG_SIZE];
int logCount = 0;
bool wifiAnnounced = false;
unsigned long nextSnapshot = 0;

struct NetMsg { char ts[24]; char msg[48]; };
QueueHandle_t netQ = NULL;

// ---- prototypes ----
void onSpike(int i, unsigned long now);
void kickNeuron(int i, float amt, unsigned long now);
void trigger(int r, unsigned long ms, const char* why);
void logEvent(const char* msg);
void saveWeights();

// =====================================================================
// PWM helpers (work on ESP32 core 2.x and 3.x)
// =====================================================================
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define NEW_LEDC 1
#else
  #define NEW_LEDC 0
#endif

void pwmSetup() {
#if NEW_LEDC
  ledcAttach(PIN_R, 5000, 8);
  ledcAttach(PIN_G, 5000, 8);
  ledcAttach(PIN_B, 5000, 8);
  ledcAttach(PIN_BUZZ, 2000, 8);
#else
  ledcSetup(0, 5000, 8); ledcAttachPin(PIN_R, 0);
  ledcSetup(1, 5000, 8); ledcAttachPin(PIN_G, 1);
  ledcSetup(2, 5000, 8); ledcAttachPin(PIN_B, 2);
  ledcSetup(3, 2000, 8); ledcAttachPin(PIN_BUZZ, 3);
#endif
}

void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  if (RGB_COMMON_ANODE) { r = 255 - r; g = 255 - g; b = 255 - b; }
#if NEW_LEDC
  ledcWrite(PIN_R, r); ledcWrite(PIN_G, g); ledcWrite(PIN_B, b);
#else
  ledcWrite(0, r); ledcWrite(1, g); ledcWrite(2, b);
#endif
}

void buzz(int freq) {
#if NEW_LEDC
  ledcWriteTone(PIN_BUZZ, freq);
#else
  ledcWriteTone(3, freq);
#endif
}

void playMel(const Note* m, uint8_t n) {
  if (!SOUND_ON) return;
  melPtr = m; melLen = n; melIdx = 0; melNext = 0;
}

void updateMel(unsigned long now) {
  if (!melPtr || now < melNext) return;
  if (melIdx >= melLen) { buzz(0); melPtr = nullptr; return; }
  buzz(melPtr[melIdx].f);
  melNext = now + melPtr[melIdx].ms;
  melIdx++;
}

void updateGlow(unsigned long now) {
  const Glow& g = GLOW[cur];
  float f = 0.65f + 0.35f * sinf(now / 600.0f);
  if (cur == R_DIZZY) f = 0.5f + 0.5f * sinf(now / 90.0f);
  float k = g.level * f;
  setRGB((uint8_t)(g.r * k), (uint8_t)(g.g * k), (uint8_t)(g.b * k));
}

// =====================================================================
// time and log
// =====================================================================
void makeTime(char* full, size_t n, char* sh, size_t m) {
  struct tm t;
  if (getLocalTime(&t, 0)) {
    strftime(full, n, "%Y-%m-%d %H:%M:%S", &t);
    strftime(sh, m, "%H:%M:%S", &t);
  } else {
    snprintf(full, n, "up+%lus", millis() / 1000);
    snprintf(sh, m, "up+%lus", millis() / 1000);
  }
}

void fsAppend(const char* ts, const char* msg) {
  File f = LittleFS.open("/log.txt", FILE_APPEND);
  if (!f) return;
  f.print(ts); f.print(" | "); f.println(msg);
  size_t s = f.size();
  f.close();
  if (s > 150000) {                       // keep roughly the last few days
    LittleFS.remove("/log_old.txt");
    LittleFS.rename("/log.txt", "/log_old.txt");
  }
}

void logEvent(const char* msg) {
  LogEntry& e = logBuf[logCount % LOG_SIZE];
  makeTime(e.ts, sizeof(e.ts), e.tshort, sizeof(e.tshort));
  strncpy(e.msg, msg, sizeof(e.msg) - 1);
  e.msg[sizeof(e.msg) - 1] = 0;
  logCount++;
  Serial.printf("[%s] %s\n", e.ts, e.msg);
  fsAppend(e.ts, e.msg);
  if (strlen(WEBHOOK_URL) > 0 && netQ) {
    NetMsg m;
    strcpy(m.ts, e.ts);
    strcpy(m.msg, e.msg);
    xQueueSend(netQ, &m, 0);              // never blocks the face; drops if the queue is full
  }
}

void printLog() {
  int total = min(logCount, LOG_SIZE);
  int start = logCount - total;
  for (int i = 0; i < total; i++) {
    LogEntry& e = logBuf[(start + i) % LOG_SIZE];
    Serial.printf("[%s] %s\n", e.ts, e.msg);
  }
}

// Runs on its own task so a slow webhook never freezes the face.
void netTask(void*) {
  NetMsg m;
  for (;;) {
    if (xQueueReceive(netQ, &m, portMAX_DELAY) != pdTRUE) continue;
    if (WiFi.status() != WL_CONNECTED) continue;
    String body = String("{\"time\":\"") + m.ts + "\",\"event\":\"" + m.msg + "\"}";
    if (strncmp(WEBHOOK_URL, "https", 5) == 0) {
      WiFiClientSecure client;
      client.setInsecure();               // hobby use: skips certificate checking
      HTTPClient http;
      http.setTimeout(3000);
      if (http.begin(client, WEBHOOK_URL)) {
        http.addHeader("Content-Type", "application/json");
        http.POST(body);
        http.end();
      }
    } else {
      WiFiClient client;
      HTTPClient http;
      http.setTimeout(3000);
      if (http.begin(client, WEBHOOK_URL)) {
        http.addHeader("Content-Type", "application/json");
        http.POST(body);
        http.end();
      }
    }
  }
}

// =====================================================================
// weights
// =====================================================================
void saveWeights() {
  prefs.begin("loki3", false);
  prefs.putInt("n", N_SYN);
  prefs.putBytes("w", weights, sizeof(weights));
  prefs.end();
}

void loadWeights() {
  for (int i = 0; i < N_SYN; i++) weights[i] = DEFAULT_W;
  prefs.begin("loki3", true);
  if (prefs.getInt("n", -1) == N_SYN && prefs.getBytesLength("w") == sizeof(weights)) {
    prefs.getBytes("w", weights, sizeof(weights));
  }
  prefs.end();
}

void printWeights() {
  Serial.print("weights:");
  for (int i = 0; i < N_SYN; i++) {
    Serial.print(' ');
    Serial.print(SYN_NAMES[i]);
    Serial.print('=');
    Serial.print(weights[i], 4);
  }
  Serial.println();
}

// =====================================================================
// STDP (event-based, scaled to seconds because people move slowly)
// =====================================================================
// Teacher spike (touch drove joy / hit drove fear) shortly AFTER a near spike: strengthen.
void stdpPotentiate(int s, unsigned long now) {
  if (lastSpike[N_NEAR] == 0) return;
  unsigned long dt = now - lastSpike[N_NEAR];
  if (dt > STDP_WINDOW_MS) return;
  if (now - lastLearn[s] < 1500) return;  // at most one update per 1.5 s
  weights[s] = fminf(1.0f, weights[s] + A_PLUS * expf(-(float)dt / STDP_TAU_MS));
  lastLearn[s] = now;
  weightsDirty = true;
  char m[48];
  snprintf(m, sizeof(m), "%s w=%.2f", s == 0 ? "joy" : "fear", weights[s]);
  logEvent(m);
}

// A new near burst starting shortly AFTER the teacher spike: weaken.
void stdpDepress(int s, unsigned long teacherTime, unsigned long now) {
  if (teacherTime == 0) return;
  unsigned long dt = now - teacherTime;
  if (dt > STDP_WINDOW_MS) return;
  weights[s] = fmaxf(0.0f, weights[s] - A_MINUS * expf(-(float)dt / STDP_TAU_MS));
  weightsDirty = true;
  char m[48];
  snprintf(m, sizeof(m), "%s w=%.2f", s == 0 ? "joy" : "fear", weights[s]);
  logEvent(m);
}

// =====================================================================
// neuron machinery
// =====================================================================
void fireNeuron(int i, unsigned long now) {
  vm[i] = 0;
  refractoryUntil[i] = now + REFRACT_MS;
  prevSpike[i] = lastSpike[i];
  lastSpike[i] = now;
  onSpike(i, now);
}

void kickNeuron(int i, float amt, unsigned long now) {
  if (now < refractoryUntil[i]) return;
  vm[i] += amt;
  if (vm[i] >= THRESH) fireNeuron(i, now);
}

void stepNeuron(int i, float input, float dt, unsigned long now) {
  if (now < refractoryUntil[i]) { vm[i] = 0; return; }
  vm[i] += dt * (-vm[i] / TAU + input);
  if (vm[i] < 0) vm[i] = 0;
  if (vm[i] >= THRESH) fireNeuron(i, now);
}

int prio(int r) {
  switch (r) {
    case R_HURT: return 6;
    case R_DIZZY: return 5;
    case R_HAPPY: return 4;
    case R_WARM: return 3;
    case R_BRIGHT: return 2;
    case R_CURIOUS: return 2;
    case R_SLEEPY: return 1;
    default: return 0;
  }
}

void trigger(int r, unsigned long ms, const char* why) {
  unsigned long now = millis();
  bool active = (now < reactUntil) && cur != R_IDLE && cur != R_SLEEPY;
  if (active && prio(r) < prio(cur)) return;
  if (!(active && cur == r)) {            // a NEW reaction: log it, sound it, flick the ear
    char m[48];
    snprintf(m, sizeof(m), "%s%s%s", REACT_NAMES[r], why[0] ? " " : "", why);
    logEvent(m);
    switch (r) {
      case R_HAPPY:   playMel(MEL_HAPPY, 2); break;
      case R_HURT:    playMel(MEL_HURT, 3); break;
      case R_CURIOUS: playMel(MEL_CURIOUS, 1); break;
      case R_WARM:    playMel(MEL_WARM, 1); break;
      case R_DIZZY:   playMel(MEL_DIZZY, 5); break;
      default: break;
    }
    twitchR = 2; twitchEnd = now + 140;   // it gives me away, every time
  }
  cur = r;
  reactUntil = now + ms;
  lastActivity = now;
}

void onSpike(int i, unsigned long now) {
  lastActivity = now;
  if (DEBUG_SPIKES) Serial.printf("spike: %s\n", NEU_NAMES[i]);
  switch (i) {
    case N_BRIGHT:
      ledUntil[0] = now + 90;
      trigger(R_BRIGHT, 2000, "");
      break;
    case N_WARM:
      trigger(R_WARM, 3000, "");
      break;
    case N_NEAR: {
      bool newBurst = (prevSpike[N_NEAR] == 0) || (now - prevSpike[N_NEAR] > 1000);
      if (newBurst) {
        stdpDepress(0, lastSpike[N_TOUCH], now);
        stdpDepress(1, lastSpike[N_HIT], now);
      }
      kickNeuron(N_JOY, weights[0] * 1.3f, now);
      kickNeuron(N_FEAR, weights[1] * 1.3f, now);
      break;
    }
    case N_TOUCH:
      kickNeuron(N_JOY, 1.3f, now);
      break;
    case N_MOTION:
      trigger(R_CURIOUS, 2000, "");
      break;
    case N_HIT:
      kickNeuron(N_FEAR, 1.5f, now);
      break;
    case N_JOY: {
      ledUntil[1] = now + 90;
      bool teacher = lastSpike[N_TOUCH] != 0 && (now - lastSpike[N_TOUCH]) < 400;
      if (teacher) stdpPotentiate(0, now);
      trigger(R_HAPPY, 2500, teacher ? "(pet)" : "(hope)");
      break;
    }
    case N_FEAR: {
      ledUntil[2] = now + 90;
      bool teacher = lastSpike[N_HIT] != 0 && (now - lastSpike[N_HIT]) < 400;
      if (teacher) stdpPotentiate(1, now);
      trigger(R_HURT, 3000, teacher ? "(hit)" : "(flinch)");
      break;
    }
  }
}

// =====================================================================
// drawing
// =====================================================================
void exprFor(int r, int& eye, int& mouth, int& drop) {
  eye = E_NORMAL; mouth = M_SMIRK; drop = 0;
  switch (r) {
    case R_HAPPY:   eye = E_HAPPY;  mouth = M_SMILE; break;
    case R_HURT:    eye = E_HURT;   mouth = M_FROWN; drop = 3; break;
    case R_WARM:    eye = E_SLEEPY; mouth = M_SMILE; break;
    case R_BRIGHT:  eye = E_SQUINT; mouth = M_FLAT;  break;
    case R_CURIOUS: eye = E_WIDE;   mouth = M_OH;    break;
    case R_SLEEPY:  eye = E_SLEEPY; mouth = M_FLAT;  drop = 3; break;
    case R_DIZZY:   eye = E_DIZZY;  mouth = M_WAVY;  drop = 2; break;
    default: break;
  }
}

// Eye geometry from Loki's face: outer corner (14,30), inner (52,40), top (36,24), bottom (34,46)
void drawEye(bool left, bool blink, int style) {
  int ox = 14, oy = 30, ix = 52, iy = 40, tx = 36, ty = 24, bx = 34, by = 46;
  if (!left) { ox = 127 - ox; ix = 127 - ix; tx = 127 - tx; bx = 127 - bx; }

  if (style == E_HURT) {                  // > <
    int sx = left ? ox + 2 : ox - 2;
    int ax = left ? ix - 2 : ix + 2;
    for (int k = 0; k < 2; k++) {
      display.drawLine(sx, 26 + k, ax, 36 + k, SSD1306_WHITE);
      display.drawLine(sx, 46 + k, ax, 36 + k, SSD1306_WHITE);
    }
    return;
  }
  if (blink) {
    display.drawLine(ox, oy, ix, iy, SSD1306_WHITE);
    display.drawLine(ox, oy + 1, ix, iy + 1, SSD1306_WHITE);
    return;
  }

  display.fillTriangle(ox, oy, tx, ty, ix, iy, SSD1306_WHITE);
  display.fillTriangle(ox, oy, bx, by, ix, iy, SSD1306_WHITE);

  int cx = (ox + ix) / 2 + lookX;
  int cy = 35 + lookY;
  switch (style) {
    case E_NORMAL:
    case E_SLEEPY:
      display.fillRoundRect(cx - 2, cy - 8, 5, 16, 2, SSD1306_BLACK);
      break;
    case E_SQUINT:
      display.fillRect(cx - 1, cy - 8, 2, 16, SSD1306_BLACK);
      break;
    case E_WIDE:
      display.fillCircle(cx, cy, 5, SSD1306_BLACK);
      break;
    case E_DIZZY: {
      float a = millis() / 120.0f;
      display.fillCircle((ox + ix) / 2 + (int)(cosf(a) * 5), 35 + (int)(sinf(a) * 4), 3, SSD1306_BLACK);
      break;
    }
    default: break;                       // E_HAPPY: no pupil, so ^ ^ is clean
  }

  int xmin = min(ox, ix) - 1;
  int w = abs(ix - ox) + 3;
  if (style == E_HAPPY) {
    display.fillRect(xmin, 38, w, 14, SSD1306_BLACK);
  } else if (style == E_SLEEPY) {
    display.fillRect(xmin, 22, w, 14, SSD1306_BLACK);
  } else if (style == E_SQUINT) {
    display.fillRect(xmin, 22, w, 5, SSD1306_BLACK);
    display.fillRect(xmin, 42, w, 8, SSD1306_BLACK);
  }
}

void drawEars(int twL, int twR, int dy) {
  display.fillTriangle(4, 18 + dy, 12 + twL, 1 + dy, 28 + twL, 14 + dy, SSD1306_WHITE);
  display.fillTriangle(123, 18 + dy, 115 - twR, 1 + dy, 99 - twR, 14 + dy, SSD1306_WHITE);
}

// Marks on the LEFT ear only: notch, scar, hoop. dx/dy follow the ear.
void drawMarks(int dx, int dy) {
  display.fillTriangle(2 + dx, 13 + dy, 8 + dx, 12 + dy, 5 + dx, 8 + dy, SSD1306_BLACK);
  display.drawLine(10 + dx, 7 + dy, 19 + dx, 13 + dy, SSD1306_BLACK);
  display.drawLine(11 + dx, 7 + dy, 20 + dx, 13 + dy, SSD1306_BLACK);
  display.drawCircle(9 + dx, 19 + dy, 2, SSD1306_WHITE);
}

void drawMouth(int style) {
  switch (style) {
    case M_SMIRK:
      display.drawLine(56, 52, 67, 50, SSD1306_WHITE);
      display.drawLine(67, 50, 72, 53, SSD1306_WHITE);
      break;
    case M_SMILE:
      display.drawLine(54, 50, 64, 54, SSD1306_WHITE);
      display.drawLine(64, 54, 74, 50, SSD1306_WHITE);
      break;
    case M_FLAT:
      display.drawLine(58, 53, 70, 53, SSD1306_WHITE);
      break;
    case M_FROWN:
      display.drawLine(54, 54, 64, 50, SSD1306_WHITE);
      display.drawLine(64, 50, 74, 54, SSD1306_WHITE);
      break;
    case M_OH:
      display.drawCircle(64, 52, 3, SSD1306_WHITE);
      break;
    case M_WAVY:
      display.drawLine(54, 52, 58, 50, SSD1306_WHITE);
      display.drawLine(58, 50, 62, 54, SSD1306_WHITE);
      display.drawLine(62, 54, 66, 50, SSD1306_WHITE);
      display.drawLine(66, 50, 70, 54, SSD1306_WHITE);
      display.drawLine(70, 54, 74, 52, SSD1306_WHITE);
      break;
  }
}

void drawFace(bool blink) {
  int eye, mouth, drop;
  exprFor(cur, eye, mouth, drop);
  display.clearDisplay();
  drawEars(twitchL, twitchR, drop);
  drawMarks(twitchL, drop);
  bool canBlink = (eye == E_NORMAL || eye == E_WIDE || eye == E_SQUINT || eye == E_SLEEPY);
  drawEye(true, blink && canBlink, eye);
  drawEye(false, blink && canBlink, eye);
  drawMouth(mouth);
  display.display();
}

void drawLog() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("LOG (");
  display.print(logCount);
  display.print(")");
  if (WiFi.status() == WL_CONNECTED) display.fillCircle(122, 3, 2, SSD1306_WHITE);
  int total = min(logCount, 4);
  for (int i = 0; i < total; i++) {
    LogEntry& e = logBuf[(logCount - 1 - i) % LOG_SIZE];
    char line[24];
    snprintf(line, sizeof(line), "%-8s %.12s", e.tshort, e.msg);
    display.setCursor(0, 12 + i * 12);
    display.print(line);
  }
  display.display();
}

void drawBar(int y, const char* label, float w) {
  display.setCursor(0, y);
  display.print(label);
  display.drawRect(40, y - 1, 86, 8, SSD1306_WHITE);
  display.fillRect(42, y + 1, (int)(w * 82), 4, SSD1306_WHITE);
}

void drawSense(float sens, float lightSm, float tempNow, float humNow, float touchD, bool nearNow, bool pirNow) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  char b[28];
  snprintf(b, sizeof(b), "L:%.2f T:%.0f H:%.0f", lightSm, isnan(tempNow) ? 0.0f : tempNow, isnan(humNow) ? 0.0f : humNow);
  display.setCursor(0, 0);  display.print(b);
  snprintf(b, sizeof(b), "touch:%.2f near:%d pir:%d", touchD, nearNow ? 1 : 0, pirNow ? 1 : 0);
  display.setCursor(0, 10); display.print(b);
  snprintf(b, sizeof(b), "sens:%.1fx  mood:%s", sens, REACT_NAMES[cur]);
  display.setCursor(0, 20); display.print(b);
  for (int i = 0; i < N_SYN; i++) drawBar(34 + i * 12, i == 0 ? "joy" : "fear", weights[i]);
  display.display();
}

// =====================================================================
// web
// =====================================================================
bool authOK() {
  if (server.arg("token") != API_TOKEN) {
    server.send(401, "application/json", "{\"error\":\"bad token\"}");
    return false;
  }
  return true;
}

void handleLog() {
  if (!authOK()) return;
  String out = "{\"mood\":\"";
  out += REACT_NAMES[cur];
  out += "\",\"weights\":{";
  for (int i = 0; i < N_SYN; i++) {
    if (i) out += ",";
    out += "\""; out += SYN_NAMES[i]; out += "\":"; out += String(weights[i], 4);
  }
  out += "},\"events\":[";
  int total = min(logCount, LOG_SIZE);
  int start = logCount - total;
  for (int i = 0; i < total; i++) {
    LogEntry& e = logBuf[(start + i) % LOG_SIZE];
    if (i) out += ",";
    out += "{\"time\":\""; out += e.ts; out += "\",\"event\":\""; out += e.msg; out += "\"}";
  }
  out += "]}";
  server.send(200, "application/json", out);
}

void handleDay() {                        // the whole saved log, plain text, oldest first
  if (!authOK()) return;
  File f = LittleFS.open("/log.txt", "r");
  if (!f) { server.send(404, "text/plain", "no log yet"); return; }
  server.streamFile(f, "text/plain");
  f.close();
}

// =====================================================================
// serial commands
// =====================================================================
float gSens = 1.0f, gLightSm = 0, gTempNow = NAN, gHumNow = NAN, gTouchD = 0;
bool gNear = false, gPir = false;

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  if (line[0] == 'd') {
    printWeights();
  } else if (line[0] == 'l') {
    printLog();
  } else if (line[0] == 'p') {
    Serial.printf("light=%.3f temp=%.1f hum=%.1f touchD=%.3f near=%d pir=%d sens=%.2f mood=%s\n",
                  gLightSm, gTempNow, gHumNow, gTouchD, gNear, gPir, gSens, REACT_NAMES[cur]);
    for (int i = 0; i < N_COUNT; i++) Serial.printf("  %s v=%.2f\n", NEU_NAMES[i], vm[i]);
    printWeights();
  } else if (line[0] == 'r') {
    for (int i = 0; i < N_SYN; i++) weights[i] = DEFAULT_W;
    saveWeights();
    logEvent("weights reset");
  } else if (line[0] == 'f') {
    int n = atoi(line.c_str() + 1);
    if (n >= 1 && n <= 7) trigger(n, 3000, "(test)");
  } else if (line[0] == 's') {
    char buf[96];
    line.toCharArray(buf, sizeof(buf));
    float v[N_SYN];
    int n = 0;
    char* tok = strtok(buf, " ");          // skip the 's'
    while ((tok = strtok(NULL, " ")) != NULL && n < N_SYN) v[n++] = atof(tok);
    if (n == N_SYN) {
      for (int i = 0; i < N_SYN; i++) weights[i] = constrain(v[i], 0.0f, 1.0f);
      saveWeights();
      logEvent("weights set via serial");
    } else {
      Serial.printf("need %d numbers, e.g. s", N_SYN);
      for (int i = 0; i < N_SYN; i++) Serial.print(" 0.30");
      Serial.println();
    }
  }
}

// =====================================================================
// setup / loop
// =====================================================================
float readLight() {
  float L = analogRead(PIN_LIGHT) / 4095.0f;
  return LIGHT_INVERT ? 1.0f - L : L;
}

float lightBase = 0, lightSm = 0;
float tempNow = NAN, humNow = NAN, tempBase = 0;
bool tempInit = false;
unsigned long nextDht = 0;
float touchSm = 0, touchBase = 1, touchD = 0;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);                  // a half-typed line must not freeze the face

  pinMode(PIN_BTN_PAGE, INPUT_PULLUP);
  pinMode(PIN_BTN_HIT, INPUT_PULLUP);
  pinMode(PIN_IR, INPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pwmSetup();
  setRGB(0, 0, 0);

  Wire.begin(21, 22);
  uint8_t addr = 0x3C;
  bool ok = display.begin(SSD1306_SWITCHCAPVCC, addr);
  if (!ok) { addr = 0x3D; ok = display.begin(SSD1306_SWITCHCAPVCC, addr); }
  if (!ok) {
    Serial.println("no OLED at 0x3C or 0x3D. Check VCC/GND, SDA=21, SCL=22.");
    while (true) delay(1000);
  }
  Serial.print("OLED up at 0x");
  Serial.println(addr, HEX);

  LittleFS.begin(true);
  loadWeights();
  printWeights();
  dht.begin();

  // starting baselines so the first reading is not a "change"
  if (HAVE_LIGHT) {
    float s = 0;
    for (int i = 0; i < 16; i++) { s += readLight(); delay(5); }
    lightSm = lightBase = s / 16.0f;
  }
  if (HAVE_TOUCH) {
    float s = 0;
    for (int i = 0; i < 16; i++) { s += touchRead(PIN_TOUCH); delay(5); }
    touchSm = touchBase = s / 16.0f;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(UTC_OFFSET_SEC, 0, "pool.ntp.org", "time.nist.gov");
  server.on("/log", handleLog);
  server.on("/day", handleDay);
  server.begin();

  netQ = xQueueCreate(16, sizeof(NetMsg));
  xTaskCreatePinnedToCore(netTask, "net", 10240, NULL, 1, NULL, 0);

  randomSeed(micros());
  unsigned long now = millis();
  nextBlink = now + 2500;
  nextLook = now + 1500;
  nextTwitch = now + 2000;
  nextSnapshot = now + 300000;
  lastActivity = now;
  logEvent("boot");
}

void loop() {
  static unsigned long lastT = millis(), lastA = 0, lastB = 0;
  static bool woke = false;
  unsigned long now = millis();
  float dt = (now - lastT) / 1000.0f;
  lastT = now;
  if (dt > 0.2f) dt = 0.2f;

  handleSerial();
  server.handleClient();

  if (!wifiAnnounced && WiFi.status() == WL_CONNECTED) {
    wifiAnnounced = true;
    Serial.print("WiFi connected. Log: http://");
    Serial.print(WiFi.localIP());
    Serial.println("/log  (add ?token= and your API_TOKEN). Whole day: /day");
    logEvent("wifi ok");
  }

  // ---- buttons ----
  if (digitalRead(PIN_BTN_PAGE) == LOW && now - lastA > 250) {
    lastA = now;
    page = (page + 1) % 3;
  }
  if (digitalRead(PIN_BTN_HIT) == LOW && now - lastB > 400) {
    lastB = now;
    kickNeuron(N_HIT, 1.5f, now);          // stand-in for a bump until the accelerometer arrives
  }

  // ---- senses -> input currents ----
  float iBright = 0, iWarm = 0, iNear = 0, iTouch = 0, iMotion = 0;

  if (HAVE_POT) gSens = 0.5f + 1.5f * (analogRead(PIN_POT) / 4095.0f);

  if (HAVE_LIGHT) {
    lightSm += (readLight() - lightSm) * 0.2f;
    float d = lightSm - lightBase;
    lightBase += (lightSm - lightBase) * dt / 20.0f;
    if (d > LIGHT_DEADBAND) iBright = (d - LIGHT_DEADBAND) * K_BRIGHT * gSens;
  }

  if (HAVE_DHT) {
    if (now >= nextDht) {
      nextDht = now + 2000;
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      if (!isnan(t)) { tempNow = t; if (!tempInit) { tempBase = t; tempInit = true; } }
      if (!isnan(h)) humNow = h;
    }
    if (tempInit) {
      float d = tempNow - tempBase;
      tempBase += (tempNow - tempBase) * dt / 180.0f;
      if (d > WARM_DEADBAND) iWarm = (d - WARM_DEADBAND) * K_WARM * gSens;
    }
  }

  if (HAVE_TOUCH) {
    touchSm += ((float)touchRead(PIN_TOUCH) - touchSm) * 0.3f;
    touchD = fabsf(touchSm - touchBase) / fmaxf(touchBase, 1.0f);
    if (touchD < 0.12f) touchBase += (touchSm - touchBase) * dt / 10.0f;
    if (touchD > TOUCH_DEADBAND) iTouch = fminf((touchD - TOUCH_DEADBAND) * 30.0f, 10.0f) * gSens;
  }

  gNear = HAVE_IR && (digitalRead(PIN_IR) == (OBSTACLE_ACTIVE_LOW ? LOW : HIGH));
  if (gNear) iNear = 5.0f * gSens;

  gPir = HAVE_PIR && now > 60000 && digitalRead(PIN_PIR) == HIGH;   // PIR is jumpy for the first minute
  if (gPir) iMotion = 3.0f * gSens;

  gLightSm = lightSm; gTempNow = tempNow; gHumNow = humNow; gTouchD = touchD;

  // ---- step the neurons ----
  stepNeuron(N_BRIGHT, iBright, dt, now);
  stepNeuron(N_WARM, iWarm, dt, now);
  stepNeuron(N_NEAR, iNear, dt, now);
  stepNeuron(N_TOUCH, iTouch, dt, now);
  stepNeuron(N_MOTION, iMotion, dt, now);
  stepNeuron(N_HIT, 0, dt, now);
  stepNeuron(N_JOY, 0, dt, now);
  stepNeuron(N_FEAR, 0, dt, now);

  // ---- reaction timeout / sleepiness ----
  if (now >= reactUntil) {
    int nxt = (now - lastActivity > SLEEP_AFTER_MS) ? R_SLEEPY : R_IDLE;
    if (nxt != cur) {
      cur = nxt;
      if (nxt == R_SLEEPY) logEvent("sleepy");
    }
  }

  // ---- save learned weights (at most every 5 s) ----
  if (weightsDirty && now - lastSave > 5000) {
    saveWeights();
    weightsDirty = false;
    lastSave = now;
  }

  // ---- sensor snapshot every 5 minutes (good rows for analysis later) ----
  if (now >= nextSnapshot) {
    nextSnapshot = now + 300000;
    char m[48];
    snprintf(m, sizeof(m), "env T=%.0f H=%.0f L=%d", isnan(tempNow) ? 0.0f : tempNow,
             isnan(humNow) ? 0.0f : humNow, (int)(lightSm * 100));
    logEvent(m);
  }

  // ---- outputs: spike LEDs, sound, glow ----
  digitalWrite(PIN_LED_Y, now < ledUntil[0]);
  digitalWrite(PIN_LED_G, now < ledUntil[1]);
  digitalWrite(PIN_LED_R, now < ledUntil[2]);
  updateMel(now);
  updateGlow(now);

  // ---- ear twitch and eye wander ----
  if (now > nextTwitch) {
    if ((now / 1000) % 2) { twitchL = 2; twitchEnd = now + 120; }
    else                  { twitchR = 2; twitchEnd = now + 120; }
    nextTwitch = now + random(4000, 9000);
  }
  if (now > twitchEnd) { twitchL = 0; twitchR = 0; }
  if (now > nextLook) {
    lookX = random(-4, 5);
    lookY = random(-2, 3);
    nextLook = now + random(1200, 3500);
  }

  // ---- blink, plus the 400 ms boot wake ----
  if (!woke && now > 400) woke = true;
  bool blink = !woke;
  if (woke && now > nextBlink) {
    blinkEnd = now + 130;
    nextBlink = now + random(2500, 6000);
  }
  if (woke && now < blinkEnd) blink = true;

  // ---- draw ----
  if (page == 0) drawFace(blink);
  else if (page == 1) drawLog();
  else drawSense(gSens, lightSm, tempNow, humNow, touchD, gNear, gPir);

  delay(30);
}
