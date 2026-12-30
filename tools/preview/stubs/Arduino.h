// Pretend Arduino, just enough to run screen sketches on a computer. Time only moves when the sketch waits.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "Print.h"
using std::max; using std::min;
// The real Arduino defines these too. They are here so that a clash shows up on the computer. HEX is missing on purpose:
// the screen library 1.8.0 clashes with it, see docs/TROUBLESHOOTING.md.
#define DEC 10
#define OCT 8
#define BIN 2
#define TWO_PI 6.283185307179586
#define HALF_PI 1.5707963267948966
#define DEG_TO_RAD 0.017453292519943295
#define RAD_TO_DEG 57.29577951308232
#define LSBFIRST 0
#define RISING 0x01
#define FALLING 0x02
#define CHANGE 0x03
#define DISABLED 0x00
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define radians(deg) ((deg) * DEG_TO_RAD)
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bit(b) (1UL << (b))
#define word(...) makeWord(__VA_ARGS__)
#define PROGMEM
#define IRAM_ATTR
#define pgm_read_byte(a) (*(const uint8_t *)(a))
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define sq(x) ((x) * (x))
#define PI 3.1415926535897932
enum { LOW = 0, HIGH = 1, INPUT = 1, OUTPUT = 3, INPUT_PULLUP = 5, INPUT_PULLDOWN = 9, OUTPUT_OPEN_DRAIN = 0x13, MSBFIRST = 1, SPI_MODE0 = 0, FSPI = 0, HSPI = 1 };
void simWait(double microseconds);              // moves the pretend clock
double simNow();                                // microseconds
int simPin(int pin);
inline void delay(uint32_t ms) { simWait(ms * 1000.0); }
inline void delayMicroseconds(uint32_t us) { simWait(us); }
inline unsigned long millis() { return (unsigned long)(simNow() / 1000); }
inline unsigned long micros() { return (unsigned long)simNow(); }
inline int simMode[64], simLevel[64];                 // what the sketch set each pin to
inline void pinMode(int p, int m) { simMode[p & 63] = m; }
inline void digitalWrite(int p, int v) { simLevel[p & 63] = v; }
inline int digitalRead(int pin) { return simPin(pin); }
inline int analogReadMilliVolts(int) { return 0; }
inline float temperatureRead() { return 41.5f; }
struct SerialStub : Print {
  using Print::write;
  size_t write(uint8_t c) override { fputc(c, stderr); return 1; }
  void begin(int) {} void flush() {} void setRxBufferSize(int) {}
  FILE *in = getenv("PREVIEW_TEXT") ? fopen(getenv("PREVIEW_TEXT"), "rb") : nullptr; int state = 0, held = -1;   // text for ai_screen
  int available() { if (!in) return 0; if (state == 0 || state == 2) return 1; held = held < 0 ? fgetc(in) : held; if (held < 0) { state = 2; } return 1; }
  int read() { if (state == 0) { state = 1; return 2; } if (state == 2) { fclose(in); in = nullptr; return 3; } int c = held; held = -1; return c; }
  int printf(const char *f, ...) { va_list a; va_start(a, f); int n = vfprintf(stderr, f, a); va_end(a); return n; }
};
extern SerialStub Serial;
void simRestart();
struct EspStub {                                // invented but believable values
  const char *getChipModel() { return "ESP32-S3"; } int getChipCores() { return 2; } uint32_t getCpuFreqMHz() { return 240; }
  uint32_t getFlashChipSize() { return 16u << 20; } uint32_t getHeapSize() { return 340000; } uint32_t getFreeHeap() { return 250000; }
  uint32_t getPsramSize() { return 8u << 20; } uint32_t getFreePsram() { return 8000000; } void restart() { simRestart(); }
};
extern EspStub ESP;
#define pdPASS 1
inline void vTaskDelete(void *) {}
inline int xTaskCreatePinnedToCore(void (*f)(void *), const char *, int, void *arg, int, void *, int) { f(arg); return pdPASS; }
