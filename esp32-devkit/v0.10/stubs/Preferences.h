#pragma once
#include <cstddef>
class Preferences { public:
  bool begin(const char*, bool=false){return true;} void end(){}
  size_t putBytes(const char*, const void*, size_t n){return n;}
  size_t getBytes(const char*, void*, size_t){return 0;}
  unsigned long getULong(const char*, unsigned long d=0){return d;}
  size_t putULong(const char*, unsigned long){return 4;}
};
