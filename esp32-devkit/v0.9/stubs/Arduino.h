#pragma once
#include <cstdio>
#include <cstdint>
inline unsigned long millis(){return 0;}
inline void delay(unsigned long){}
inline void pinMode(int,int){}
inline int digitalRead(int){return 0;}
inline int analogRead(int){return 0;}
inline uint32_t touchRead(int){return 0;}
#define INPUT 1
#define HIGH 1
class SerialT { public: void begin(int){} void printf(const char*, ...){}
  void println(const char*){} void print(const char*){} };
extern SerialT Serial;
