// Keys - reads the calculator's own keys in the background, so none is missed while the screen is being drawn. MIT licence.
// Apps do not use this file directly: the framework passes keys to App::key(). See Calc.h.
#pragma once
#include <Arduino.h>
#include <Ticker.h>
#include "driver/gpio.h"

// The value App::key() receives. Digits and . + - * / are themselves.
enum Key : char { KEY_EXE = '=', KEY_DELETE = 'D', KEY_AC = 'A', KEY_INSERT = 'E', KEY_SHIFT = 'S', KEY_VARIABLE = 'V',
                  KEY_FUNCTION = 'F', KEY_CATALOG = 'C', KEY_DOWN = 'v', KEY_FORMAT = 'f' };       // KEY_INSERT is the x10^ key

class Keys {
 public:
  enum Kind : uint8_t { TAP, HOLD, REPEAT };
  struct Event { char key; Kind kind; };

  void start() {                                     // pin 7 (RESET) must already be LOW
    for (int c : COL) pinMode(c, INPUT_PULLUP);
    for (int r : ROW) { digitalWrite(r, HIGH); pinMode(r, OUTPUT); digitalWrite(r, HIGH); gpio_set_drive_capability((gpio_num_t)r, GPIO_DRIVE_CAP_0); }
    memset(history, 0, sizeof history); memset(on, 0, sizeof on); head = tail = 0; waitForRelease = true; quiet = 0; enabled = true;
    if (!ticking) { self() = this; ticker.attach_ms(8, [] { self()->poll(); }); ticking = true; }
  }
  void stop() { enabled = false; while (busy) delay(1); }                       // the calculator needs the pins now
  bool next(Event &e) { if (tail == head) return false; e = queue[tail]; tail = (tail + 1) % SIZE; return true; }
  const char *holdKeys = "09.E";                     // these do something else when held, so a tap counts when let go
  bool anyDown() const { return quiet < 4; }

 private:
  static const int SIZE = 16;
  static constexpr int ROW[5] = {44, 17, 18, 15, 16}, COL[5] = {42, 39, 40, 6, 5};   // KPO6,3,2,1,0 (44 = RX) and KPI7,6,5,4,3
  static constexpr char MAP[5][6] = {"SVFvC", "789DA", "456*/", "123+-", "0.Ef="};
  static Keys *&self() { static Keys *p = nullptr; return p; }
  Ticker ticker; Event queue[SIZE]; volatile int head = 0, tail = 0, quiet = 0;
  volatile bool enabled = false, busy = false, waitForRelease = true; bool ticking = false;
  uint8_t history[25]; bool on[25], held[25]; uint32_t since[25], repeated[25];

  bool waits(char k) const { return strchr(holdKeys, k) != nullptr; }
  void push(char k, Kind kind) { int n = (head + 1) % SIZE; if (n != tail) { queue[head] = {k, kind}; head = n; } }
  void poll() {
    if (!enabled) return;
    busy = true;
    uint32_t now = millis(), mask = 0; int n = 0;
    for (int r = 0; r < 5; r++) {
      digitalWrite(ROW[r], LOW); delayMicroseconds(40);
      for (int c = 0; c < 5; c++) if (digitalRead(COL[c]) == LOW) { mask |= 1u << (r * 5 + c); n++; }
      digitalWrite(ROW[r], HIGH); delayMicroseconds(15);
    }
    quiet = n ? 0 : min(quiet + 1, 100);
    if (waitForRelease) { if (quiet >= 4) waitForRelease = false; busy = false; return; }
    if (n <= 2) for (int i = 0; i < 25; i++) {                                    // three at once can look like a fourth
      char k = MAP[i / 5][i % 5]; history[i] = history[i] << 1 | (mask >> i & 1);
      if (!on[i] && (history[i] & 7) == 7) { on[i] = true; held[i] = false; since[i] = now; repeated[i] = now + 450; if (!waits(k)) push(k, TAP); }
      else if (on[i] && (history[i] & 7) == 0) { on[i] = false; if (waits(k) && !held[i]) push(k, TAP); }
      else if (on[i] && waits(k)) { if (!held[i] && now - since[i] > (k == '0' || k == '9' ? 900u : 550u)) { held[i] = true; push(k, HOLD); } }
      else if (on[i] && (int32_t)(now - repeated[i]) > 0 && head == tail) { repeated[i] = now + 120; push(k, REPEAT); }
    }
    busy = false;
  }
};
