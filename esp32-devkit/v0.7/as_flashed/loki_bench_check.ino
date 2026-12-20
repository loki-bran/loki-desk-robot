// Loki bench check v0.7-a, 2026-12-20
// Pins are the ones on Xenia's breadboard tonight:
//   OLED  SDA -> GPIO21, SCL -> GPIO22, VCC -> 3V3, GND -> GND, addr 0x3C
//   DHT11 data -> GPIO16 (the pin silked RX2), VCC -> 3V3, GND -> GND
// Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library (Adafruit
//   pulls Unified Sensor itself). Board: DOIT ESP32 DEVKIT V1 or ESP32 Dev Module.
// Port: whatever appears in Tools > Port when the cable is in.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define PIN_SDA   21
#define PIN_SCL   22
#define OLED_ADDR 0x3C
#define PIN_DHT   16

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
DHT dht(PIN_DHT, DHT11);

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(PIN_SDA, PIN_SCL);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED: no answer at 0x3C. Check SDA 21, SCL 22, 3V3, GND.");
    while (true) delay(1000);
  }
  Serial.println("OLED ok at 0x3C");

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.println("Loki");
  oled.setTextSize(1);
  oled.setCursor(0, 22);
  oled.println("v0.7-a bench check");
  oled.println("SDA 21 / SCL 22");
  oled.display();

  dht.begin();
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  char line[32];

  oled.fillRect(0, 44, 128, 20, SSD1306_BLACK);
  oled.setTextSize(1);
  oled.setCursor(0, 46);
  if (isnan(t) || isnan(h)) {
    oled.print("DHT: nan (pin 16?)");
    Serial.println("DHT: nan");
  } else {
    snprintf(line, sizeof(line), "T %.1f C  H %.0f %%", t, h);
    oled.print(line);
    Serial.println(line);
  }
  oled.display();
  delay(2000);
}
