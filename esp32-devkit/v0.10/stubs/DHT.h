#pragma once
/* stub for Adafruit "DHT sensor library" (DHT.h), syntax check only */
#define DHT11 11
#define DHT22 22
class DHT { public:
  DHT(int pin, int type) {}
  void begin(){}
  float readTemperature(bool force=false){return 0.0f;}
  float readHumidity(bool force=false){return 0.0f;}
};
