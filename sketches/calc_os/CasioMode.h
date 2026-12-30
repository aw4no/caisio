// CasioMode - lets the calculator run normally, and notices when key 9 is held. MIT licence.
//   casioStart();                 lets go of the screen and keys, then of RESET
//   if (casioNineHeld()) ...      call often. True once 9 has been held for about 1.5 seconds
// It only listens: every pin is an input, so the calculator cannot be disturbed. Tested in simulation, not on a real unit.
#pragma once
#include <Arduino.h>
#include <SPI.h>

inline void casioStart(SPIClass &spi) {
  spi.end();
  for (int p : {8, 9, 10, 11, 12}) pinMode(p, INPUT);                              // screen
  for (int p : {42, 39, 40, 6, 5, 44, 17, 18, 15, 16}) pinMode(p, INPUT);          // keys
  delay(5);
  pinMode(7, INPUT);                                                               // RESET rises: the calculator wakes
}

// 9 joins column KPI5 (IO40) to row KPO3 (IO17), so while it is held those two wires always match. For 3, 6, x10^ and
// FUNCTION, which share the column, they differ whenever the calculator checks another row. Columns IO39 and IO42 show the
// resting level. If the calculator is not checking rows at all, the key cannot be told from its column, so that needs 3 s.
inline bool casioNineHeld() {
  static uint32_t since = 0, last = 0; static int yes = 0, no = 0;
  int active = 0, differ = 0, telling = 0, total = 0; uint32_t t0 = millis();
  while (millis() - t0 < 40) {
    for (int i = 0; i < 50; i++) {
      int col = digitalRead(40), row = digitalRead(17), rest = digitalRead(39);
      total++; if (col != row) differ++;
      if (col != rest && rest == digitalRead(42)) active++;
      int r = digitalRead(16); if (r != digitalRead(15) || r != digitalRead(18) || r != row) telling++;
    }
    delayMicroseconds(200);
  }
  uint32_t now = millis();
  if (!active) { if (since && now - last > 200) since = 0; return false; }          // not held, or between two checks
  last = now;
  if (!since) { since = now; yes = no = 0; }
  if (differ * 50 > total) no++; else if (telling) yes++;
  if (no > 1 && no * 4 > yes) return false;                                         // another key of that column
  if ((yes >= 3 && now - since > 1500) || now - since > 3000) { since = 0; return true; }
  return false;
}
