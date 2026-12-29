#pragma once
#include <map>
#include <string>
struct Preferences {
  std::map<std::string, uint32_t> v;
  bool begin(const char *, bool = false) { return true; }
  uint32_t getUInt(const char *k, uint32_t d = 0) { return v.count(k) ? v[k] : d; }
  size_t putUInt(const char *k, uint32_t x) { v[k] = x; return 4; }
};
