#pragma once
#include <cstdio>
#define SSD1306_WHITE 1
#define SSD1306_SWITCHCAPVCC 2
class Adafruit_SSD1306 { public:
  Adafruit_SSD1306(int w,int h,void* wire,int r){}
  ~Adafruit_SSD1306(){}
  bool begin(int a,int b){return true;}
  void clearDisplay(){} void setTextColor(int){} void setTextSize(int){}
  void drawLine(int,int,int,int,int){} void drawCircleHelper(int,int,int,int,int){}
  void drawCircle(int,int,int,int){} void fillCircle(int,int,int,int){}
  void drawTriangle(int,int,int,int,int,int,int){}
  void setCursor(int,int){} void print(const char*){} void display(){}
  void printf(const char*, ...){}
};
