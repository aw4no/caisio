// Shows any AI's answer on the calculator screen. Upload this once; no code is needed after that.
// Then open tools/send/index.html in Chrome or Edge on the computer, paste the answer and press Send.
// Pages turn by themselves until you press a key.
// Keys: 6 or DOWN or EXE = next, 4 or DEL = back, 0 = first page, 5 = turn by itself on or off.
// Press 9 = use the normal calculator. Hold 9 for 2 seconds there, or tap BOOT, = back here. The answer is erased when you swap.
// BOOT: tap = next, hold = back.
// The answer lives in memory only and is gone when the power is cut. No Wi-Fi, no Bluetooth. Not for exams.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "driver/gpio.h"
#include "MathText.h"
#include "MathPage.h"
#include "Keypad.h"
#include "CasioMode.h"
#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16 * 1024);            // deeply nested formulas need more room than the usual 8 KB
#endif

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);    // CS, A0, RSTB, CLK, SDA
MathText m(lcd);
MathPage doc(lcd, m);
Keypad keys;

const int SECONDS = 9, MAX_TEXT = 16000;        // time per page, longest answer in bytes
const char WELCOME[] = R"(# AI screen
Ready. Open **tools/send** on the computer, paste an AI answer and press Send.

# Keys
- 6 = next, 4 = back
- 0 = first page, 9 = Casio
- 5 = auto on or off

$$\int_0^\infty e^{-x^2}\,dx = \frac{\sqrt{\pi}}{2}$$
)";
char text[MAX_TEXT + 1], in[MAX_TEXT + 1];
int got = 0, page = 0, pages = 1, repeats = 2; bool framed = false, wasDown = false, held = false, full = false, automatic = true;
uint32_t started = 0, pressed = 0, lastFull = 0, lastByte = 0;

void go(int p) { page = (p + pages) % pages; doc.draw(page); repeats = 2; started = millis(); }
void openText() {
  in[got] = 0; memcpy(text, in, got + 1); got = 0; framed = false;
  int before = m.problems(); pages = doc.open(text); int bad = 0;
  for (int i = 0; i < pages; i++) { doc.draw(i); }                       // try every page, so problems show up now
  bad = m.problems() - before; go(0);
  if (full) Serial.println("Too long: the end was cut off.");
  if (bad) Serial.printf("OK, %d pages. Some of it could not be drawn, last: %s\n", pages, m.lastProblem());
  else Serial.printf("OK, %d pages, everything drawn\n", pages);
  full = false;
}
void readUsb() {
  while (Serial.available()) {
    int c = Serial.read(); if (c < 0) break;
    lastByte = millis();
    if (c == 2) { got = 0; framed = true; full = false; }                  // start of an answer
    else if (c == 3) openText();                                           // end of an answer
    else if (c == 14) go(page + 1);
    else if (c == 15) go(page - 1);
    else if (c == 16) { automatic = !automatic; started = millis(); }
    else if (got < MAX_TEXT) in[got++] = (char)c;
    else full = true;
  }
  if (got && !framed && millis() - lastByte > 400) openText();             // typed in the Serial Monitor
  if (framed && millis() - lastByte > 5000) { framed = false; got = 0; }   // the sender stopped half way
}

void startEsp32() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  lcd.begin(250000);                                                     // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  keys.begin();
  strcpy(text, WELCOME); pages = doc.open(text); automatic = true; go(0);
}
bool casio = false;
void startCasio() {
  memset(text, 0, sizeof text); memset(in, 0, sizeof in); got = 0; framed = false;      // answers are not kept: not for exams
  lcd.clear(); m.title("Casio mode"); m.text(4, 16, "Press ON to start it."); m.text(4, 32, "To come back: hold 9"); m.text(4, 45, "for 2 seconds.");
  lcd.display(true); lcd.display(true);
  delay(1500); while (keys.down()) delay(10);                            // wait until 9 is let go
  casioStart(lcdSpi); casio = true;
  Serial.println("Casio mode. Hold 9 for 2 seconds, or tap BOOT, to come back.");
}

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // optional screen power wire
  pinMode(0, INPUT_PULLUP);
  Serial.setRxBufferSize(4096); Serial.begin(115200);
  delay(200);
  startEsp32();
}

void loop() {
  if (casio) {
    while (Serial.available()) Serial.read();
    bool boot = digitalRead(0) == LOW;
    if (casioNineHeld() || boot) {
      casio = false; startEsp32();
      while (keys.down() || digitalRead(0) == LOW) delay(10);            // do not swap again on the same press
      delay(50); keys.pressed(); wasDown = false;
    }
    return;
  }
  readUsb();
  uint32_t now = millis();
  switch (keys.pressed()) {
    case '6': case KEY_DOWN: case KEY_EXE: automatic = false; go(page + 1); break;
    case '4': case KEY_DELETE: automatic = false; go(page - 1); break;
    case '0': automatic = false; go(0); break;
    case '5': automatic = !automatic; started = millis(); break;
    case '9': startCasio(); return;
  }
  bool down = digitalRead(0) == LOW;
  if (down && !wasDown) { pressed = now; held = false; }
  if (down && !held && now - pressed > 600) { held = true; go(page - 1); }
  if (!down && wasDown && !held && now - pressed > 20) go(page + 1);
  wasDown = down;
  if (automatic && !down && pages > 1 && !framed && millis() - started > SECONDS * 1000UL) go(page + 1);
  if (repeats > 0 || now - lastFull > 1000) { lastFull = now; if (repeats) repeats--; lcd.display(true); }   // resend to repair lost data
  delay(10);
}
