#pragma once
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t *b, size_t n) { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
  size_t write(const char *s) { return write((const uint8_t *)s, strlen(s)); }
  size_t print(const char *s) { return write(s); }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(int v) { return num("%d", v); }
  size_t print(unsigned v) { return num("%u", v); }
  size_t print(long v) { return num("%ld", v); }
  size_t print(unsigned long v) { return num("%lu", v); }
  size_t print(double v, int digits = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", digits, v); return write(b); }
  size_t println() { return write((uint8_t)'\n'); }
  template <class T> size_t println(T v) { size_t n = print(v); return n + println(); }
 private:
  template <class T> size_t num(const char *f, T v) { char b[24]; snprintf(b, sizeof b, f, v); return write(b); }
};
