// Loki bench check, v0.7-a. 2026-12-21
// The repo copy. What actually ran on Xenia's board is kept byte for byte at
// as_flashed/loki_bench_check.ino. This file is that sketch with the pin
// block removed and the numbers taken from pins.h instead: the diff is the
// four #defines, one #include, and the two call sites that used the old names.
// Nothing else in the program changed, so what the screen showed is still
// evidence for this file.
//
// Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library (Adafruit
//   pulls Unified Sensor itself). Board: DOIT ESP32 DEVKIT V1 or ESP32 Dev Module.
// Port: whatever appears in Tools > Port when the cable is in.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#include "pins.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
DHT dht(PIN_DHT, DHT11);

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, PIN_OLED_ADDR)) {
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
