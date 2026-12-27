#pragma once
class TwoWire { public:
  void begin(int a=0,int b=0){}
  void beginTransmission(int){} int endTransmission(){return 0;}
};
extern TwoWire Wire;
