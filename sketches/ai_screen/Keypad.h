// Keypad - reads 25 of the calculator's own keys. MIT licence.
//   Keypad keys;  keys.begin();       after pin 7 (RESET) is LOW
//   char k = keys.pressed();          0, or a key once each time it is pushed
// Mapped by pressing keys on one real unit. Not wired: the arrows except DOWN, OK, SETTINGS, x to log, and Ans to ).
#pragma once
#include <Arduino.h>
#include "driver/gpio.h"

enum Key : char { KEY_SHIFT = 'S', KEY_VARIABLE = 'V', KEY_FUNCTION = 'F', KEY_DOWN = 'v', KEY_CATALOG = 'C', KEY_DELETE = 'D', KEY_AC = 'A',
                  KEY_POWER10 = 'E', KEY_FORMAT = 'f', KEY_EXE = '=' };            // the rest are '0' to '9' and . + - * /

class Keypad {
 public:
  void begin() {
    for (int c : COL) pinMode(c, INPUT_PULLUP);
    for (int r : ROW) { digitalWrite(r, HIGH); pinMode(r, OUTPUT); digitalWrite(r, HIGH); gpio_set_drive_capability((gpio_num_t)r, GPIO_DRIVE_CAP_0); }
  }
  char down() {                                    // the key held right now, 0 for none or several
    char key = 0; int n = 0;
    for (int r = 0; r < 5; r++) {
      digitalWrite(ROW[r], LOW); delayMicroseconds(60);
      for (int c = 0; c < 5; c++) if (digitalRead(COL[c]) == LOW) { key = MAP[r][c]; n++; }
      digitalWrite(ROW[r], HIGH); delayMicroseconds(30);
    }
    return n == 1 ? key : 0;
  }
  char pressed() {
    char k = down(); if (k) { delay(12); if (down() != k) k = 0; }                  // must still be there: not a bounce
    if (k == held) return 0;
    held = k; return k;
  }
 private:
  static constexpr int ROW[5] = {44, 17, 18, 15, 16}, COL[5] = {42, 39, 40, 6, 5};   // KPO6,3,2,1,0 and KPI7,6,5,4,3. 44 = RX
  static constexpr char MAP[5][6] = {"SVFvC", "789DA", "456*/", "123+-", "0.Ef="};
  char held = 0;
};
