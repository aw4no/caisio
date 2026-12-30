// Easy.h - does the hard parts: screen, keys, and swapping with the normal calculator. No need to change this file.
#pragma once
#include <SPI.h>
#include <CasioST75256.h>
#include "driver/gpio.h"
#include "MathText.h"
#include "Keys.h"
#include "CasioMode.h"

// These three are written in my_calculator.ino
void drawScreen();
void onKey(char k);
void onHold(char k);
extern const char HOLD_KEYS[], RETURN_KEY;

inline SPIClass easySpi(FSPI);
inline CasioST75256 lcd(10, 9, 8, 12, 11, &easySpi);     // CS, A0, RSTB, CLK, SDA
inline MathText m(lcd);
inline Keys easyKeys;
inline bool easyDirty = true, easyCasio = false;

inline void redraw() { easyDirty = true; }               // ask for a new picture

inline void startEsp32() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW); delay(200);       // calculator's own chip off, always first
  lcd.begin(250000);                                                                // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  easyKeys.holdKeys = HOLD_KEYS; easyKeys.start(); easyCasio = false; redraw();
}
inline void swapToCasio() {                              // the normal calculator runs. Hold RETURN_KEY there, or tap BOOT, to come back
  lcd.clear(); m.title("Casio mode"); m.text(4, 16, "Press ON to start it."); m.textf(4, 32, "To come back: hold %c", RETURN_KEY); m.text(4, 45, "for 2 seconds.");
  lcd.display(true); lcd.display(true); delay(1200); while (easyKeys.anyDown()) delay(10);
  easyKeys.stop(); casioStart(easySpi); easyCasio = true;
}

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW); delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }             // optional screen power wire. Never LOW: joined to 3V3
  pinMode(0, INPUT_PULLUP); Serial.begin(115200); startEsp32();
  lcd.clear(); m.centered(20, "Modified calculator"); m.centered(34, "Not for exams"); lcd.display(true); lcd.display(true); delay(1200);
}
void loop() {
  static uint32_t changed = 0, full = 0; static bool unsure = false;
  if (easyCasio) { if (casioKeyHeld(RETURN_KEY) || digitalRead(0) == LOW) casioReturn(); return; }
  Keys::Event e;
  while (!easyCasio && easyKeys.next(e)) { if (e.kind == Keys::HOLD) onHold(e.key); else onKey(e.key); }
  if (easyCasio) return;
  if (easyDirty) { easyDirty = false; lcd.clear(); drawScreen(); lcd.display(); changed = millis(); unsure = true; }
  else if ((unsure && millis() - changed > 150) || millis() - full > 2000) { unsure = false; full = millis(); lcd.display(true); }   // repairs lost pixels
  delay(8);
}
