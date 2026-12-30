// Pretend timer: the preview tool calls every ticker as its clock moves.
#pragma once
#include <stdint.h>
struct Ticker { void attach_ms(uint32_t ms, void (*f)()) { every() = ms; call() = f; } void detach() { call() = nullptr; }
  static uint32_t &every() { static uint32_t v = 0; return v; } static void (*&call())() { static void (*f)() = nullptr; return f; } };
