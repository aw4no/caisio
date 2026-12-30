// CasioMode - lets the calculator run normally, and notices when one of the keys 1 to 9 is held. MIT licence.
//   casioStart(spi);                 lets go of the screen and keys, then of RESET
//   if (casioKeyHeld('7')) ...       call often. True once that key has been held for about 1.5 seconds
//   casioReturn();                   back to the ESP32 by restarting it, so every swap is as clean as switching on
// While the calculator runs, every pin only listens. Needs the 6 wires of keys 1 to 9.
// Never pull IO13 or IO14 LOW to "power-cycle" the screen: that pad is joined to 3V3, so it is a short circuit.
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
inline void casioReturn() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);                  // stop the calculator's chip
  Serial.println("Back to the ESP32: restarting."); Serial.flush(); delay(50); ESP.restart();
}

// A held key joins its column to its row, so those two wires always match. For another key of the same column they differ
// whenever the calculator checks another row. The two other columns show the resting level. If the calculator is not
// checking rows at all, a key cannot be told from its column, so that needs 3 s.
inline bool casioKeyHeld(char key) {
  static const int COLS[] = {42, 39, 40}, ROWS[] = {15, 18, 17};                   // KPI7, KPI6, KPI5 and KPO1, KPO2, KPO3
  static uint32_t since = 0, last = 0; static int yes = 0, no = 0;
  if (key < '1' || key > '9') return false;
  int c = (key - '1') % 3, r = (key - '1') / 3, active = 0, differ = 0, telling = 0, total = 0; uint32_t t0 = millis();
  while (millis() - t0 < 40) {
    for (int i = 0; i < 50; i++) {
      int col = digitalRead(COLS[c]), row = digitalRead(ROWS[r]), rest = digitalRead(COLS[(c + 1) % 3]);
      total++; if (col != row) differ++;
      if (col != rest && rest == digitalRead(COLS[(c + 2) % 3])) active++;
      if (row != digitalRead(ROWS[(r + 1) % 3]) || row != digitalRead(ROWS[(r + 2) % 3])) telling++;
    }
    delayMicroseconds(200);
  }
  uint32_t now = millis();
  if (!active) { if (now - last > 200) since = 0; return false; }                   // not held, or between two checks
  if (now - last > 400) since = 0;                                                  // an old press does not count
  last = now;
  if (!since) { since = now; yes = no = 0; }
  if (differ * 50 > total) no++; else if (telling) yes++;
  if (no > 1 && no * 4 > yes) return false;                                         // another key of that column
  if ((yes >= 3 && now - since > 1500) || now - since > 3000) { since = 0; return true; }
  return false;
}
