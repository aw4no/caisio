#pragma once
#include <stddef.h>
#include <stdint.h>
struct SPISettings { SPISettings(uint32_t, int, int) {} };
struct SPIClass {
  SPIClass(int = 0) {}
  void begin(int = -1, int = -1, int = -1, int = -1) {}
  void end() {}
  void beginTransaction(SPISettings) {}
  void endTransaction() {}
  uint8_t transfer(uint8_t b) { return b; }
  void writeBytes(const uint8_t *, uint32_t) {}
};
extern SPIClass SPI;
