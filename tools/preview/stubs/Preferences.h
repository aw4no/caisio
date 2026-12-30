#pragma once
#include <map>
#include <stdint.h>
#include <string>
struct Preferences {
  std::map<std::string, uint32_t> v; std::map<std::string, double> d;
  bool begin(const char *, bool = false) { return true; }
  uint32_t getUInt(const char *k, uint32_t x = 0) { return v.count(k) ? v[k] : x; }
  size_t putUInt(const char *k, uint32_t x) { v[k] = x; return 4; }
  double getDouble(const char *k, double x = 0) { return d.count(k) ? d[k] : x; }
  size_t putDouble(const char *k, double x) { d[k] = x; return 8; }
};
