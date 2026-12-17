// Fox-eyed OLED face + weights that survive power-off
// Board: ESP32 Dev Module | Libraries: Adafruit SSD1306, Adafruit GFX
//
// WIRING
//   OLED:  VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
//   Button A (mood):  one leg GPIO4, other leg GND
//   Button B (teach): one leg GPIO5, other leg GND
//
// SERIAL (115200 baud)
//   d            -> print weights (copy these to back up / move to a new board)
//   s 0.35 0.20  -> set weights from numbers and save
//   r            -> reset weights to defaults

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
Preferences prefs;

const int BTN_MOOD = 4;
const int BTN_TEACH = 5;

// ---- the "brain": synapse weights (placeholder for the SNN later) ----
const int N_SYN = 2;
const float DEFAULT_W = 0.10;
float weights[N_SYN];

// ---- face state ----
int mood = 0;                 // 0 neutral, 1 happy, 2 sleepy
int lookX = 0, lookY = 0;
unsigned long nextBlink = 0, blinkEnd = 0, nextLook = 0;
unsigned long lastBtnA = 0, lastBtnB = 0;

// ---------- saving / loading ----------
void saveWeights() {
  prefs.begin("brain", false);
  prefs.putInt("n", N_SYN);
  prefs.putBytes("w", weights, sizeof(weights));
  prefs.end();
}

void loadWeights() {
  for (int i = 0; i < N_SYN; i++) weights[i] = DEFAULT_W;
  prefs.begin("brain", true);
  // only load if the saved structure matches the current one
  if (prefs.getInt("n", -1) == N_SYN &&
      prefs.getBytesLength("w") == sizeof(weights)) {
    prefs.getBytes("w", weights, sizeof(weights));
  }
  prefs.end();
}

void printWeights() {
  Serial.print("weights:");
  for (int i = 0; i < N_SYN; i++) {
    Serial.print(' ');
    Serial.print(weights[i], 4);
  }
  Serial.println();
}

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  if (line[0] == 'd') {
    printWeights();
  } else if (line[0] == 'r') {
    for (int i = 0; i < N_SYN; i++) weights[i] = DEFAULT_W;
    saveWeights();
    Serial.println("reset");
  } else if (line[0] == 's') {
    float v[N_SYN];
    int got = sscanf(line.c_str(), "s %f %f", &v[0], &v[1]);
    if (got == N_SYN) {
      for (int i = 0; i < N_SYN; i++) weights[i] = constrain(v[i], 0.0f, 1.0f);
      saveWeights();
      Serial.println("saved");
    } else {
      Serial.println("need 2 numbers, e.g. s 0.35 0.20");
    }
  }
}

// ---------- drawing ----------
// Fox eye: slanted almond, outer corner high, inner corner low, slit pupil.
void drawEye(bool left, bool blink) {
  int ox = 14, oy = 30;   // outer corner
  int ix = 52, iy = 40;   // inner corner
  int tx = 36, ty = 24;   // top of almond
  int bx = 34, by = 46;   // bottom of almond
  if (!left) {            // mirror for the right eye
    ox = 127 - ox; ix = 127 - ix; tx = 127 - tx; bx = 127 - bx;
  }

  if (blink) {
    display.drawLine(ox, oy, ix, iy, SSD1306_WHITE);
    display.drawLine(ox, oy + 1, ix, iy + 1, SSD1306_WHITE);
    return;
  }

  display.fillTriangle(ox, oy, tx, ty, ix, iy, SSD1306_WHITE);
  display.fillTriangle(ox, oy, bx, by, ix, iy, SSD1306_WHITE);

  // slit pupil (black on the lit eye)
  int cx = (ox + ix) / 2 + lookX;
  int cy = 35 + lookY;
  display.fillRoundRect(cx - 2, cy - 8, 5, 16, 2, SSD1306_BLACK);

  int xmin = min(ox, ix) - 1;
  int w = abs(ix - ox) + 3;
  if (mood == 1) {        // happy: cut the bottom -> ^ ^
    display.fillRect(xmin, 37, w, 12, SSD1306_BLACK);
  } else if (mood == 2) { // sleepy: cut the top
    display.fillRect(xmin, 20, w, 15, SSD1306_BLACK);
  }
}

void drawEars() {
  display.drawTriangle(4, 18, 12, 1, 28, 14, SSD1306_WHITE);
  display.drawTriangle(123, 18, 115, 1, 99, 14, SSD1306_WHITE);
}

void drawFace(bool blink) {
  display.clearDisplay();
  drawEars();
  drawEye(true, blink);
  drawEye(false, blink);

  // weight 0 as a little bar at the bottom
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56);
  display.print("W:");
  display.print(weights[0], 2);
  display.drawRect(50, 56, 76, 7, SSD1306_WHITE);
  display.fillRect(52, 58, (int)(weights[0] * 72), 3, SSD1306_WHITE);
  display.display();
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(BTN_MOOD, INPUT_PULLUP);
  pinMode(BTN_TEACH, INPUT_PULLUP);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found - check wiring/address");
    while (true) delay(1000);
  }

  loadWeights();
  printWeights();
  randomSeed(micros());
  nextBlink = millis() + 2500;
  nextLook = millis() + 1500;
}

void loop() {
  unsigned long now = millis();
  handleSerial();

  // Button A: cycle mood
  if (digitalRead(BTN_MOOD) == LOW && now - lastBtnA > 250) {
    lastBtnA = now;
    mood = (mood + 1) % 3;
  }

  // Button B: "teach" -> strengthen weight 0 and save it
  if (digitalRead(BTN_TEACH) == LOW && now - lastBtnB > 250) {
    lastBtnB = now;
    weights[0] = min(1.0f, weights[0] + 0.05f);
    saveWeights();
    mood = 1;
  }

  // wander eyes
  if (now > nextLook) {
    lookX = random(-4, 5);
    lookY = random(-2, 3);
    nextLook = now + random(1200, 3500);
  }

  // blink
  bool blink = false;
  if (now > nextBlink) {
    blinkEnd = now + 130;
    nextBlink = now + random(2500, 6000);
  }
  if (now < blinkEnd) blink = true;

  drawFace(blink);
  delay(30);
}
