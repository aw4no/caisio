// Shows any AI's answer on the calculator screen. Upload this once; no code is needed after that.
// Then open tools/send/index.html in Chrome or Edge on the computer, paste the answer and press Send.
//
// Keys:  8 page before   2 next page   1 turn by itself on or off   3 last or first page   7 normal calculator
// In the normal calculator: press ON to start it, hold 7 for 2 seconds (or tap BOOT) to come back.
// BOOT here: tap = next page, hold 2 seconds = restart, which also repairs the screen.
// The answer lives in memory only and is gone after a swap or without power. No Wi-Fi, no Bluetooth. Not for exams.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "driver/gpio.h"
#include "MathText.h"
#include "MathPage.h"
#include "Keys.h"
#include "CasioMode.h"
#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16 * 1024);            // deeply nested formulas need more room than the usual 8 KB
#endif

const char KEY_BEFORE = '8', KEY_NEXT = '2', KEY_AUTO = '1', KEY_ENDS = '3', KEY_CASIO = '7';     // change keys here (1 to 9)
const int SECONDS = 9, MAX_TEXT = 16000;        // time per page, longest answer in bytes

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);    // CS, A0, RSTB, CLK, SDA
MathText m(lcd);
MathPage doc(lcd, m);
Keys keys;                                      // reads the keys in the background, also while the screen is being sent

const char WELCOME[] = R"(# AI screen
Open **tools/send** on the computer, paste an AI answer, press Send. Not for exams.

# Keys
- 8 = before, 2 = next
- 1 = auto on or off
- 7 = Casio, hold 7 = back
)";
char text[MAX_TEXT + 1], in[MAX_TEXT + 1];
int got = 0, page = 0, pages = 1;
bool framed = false, full = false, automatic = true, casio = false, dirty = true, unsure = false, bootWas = false;
uint32_t started = 0, bootSince = 0, changed = 0, lastFull = 0, lastByte = 0;

void go(int p) { page = (p % pages + pages) % pages; started = millis(); dirty = true; }

void openText() {
  in[got] = 0; memcpy(text, in, got + 1); got = 0; framed = false;
  int before = m.problems(); pages = max(1, doc.open(text));
  for (int i = 0; i < pages; i++) doc.draw(i);                             // try every page, so problems show up now
  int bad = m.problems() - before; automatic = true; go(0);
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

void startCasio() {
  memset(text, 0, sizeof text); memset(in, 0, sizeof in);                  // answers are not kept: not for exams
  lcd.clear(); m.title("Casio mode"); m.text(4, 16, "Press ON to start it.");
  m.textf(4, 32, "To come back: hold %c", KEY_CASIO); m.text(4, 45, "for 2 seconds.");
  lcd.display(true); lcd.display(true);
  Serial.printf("Casio mode. Hold %c for 2 seconds, or tap BOOT, to come back.\n", KEY_CASIO);
  delay(1200); while (keys.anyDown()) delay(10);                           // wait until the key is let go
  keys.stop(); casioStart(lcdSpi); casio = true;
}

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);          // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }   // never LOW: this pad is joined to 3V3
  pinMode(0, INPUT_PULLUP);
  Serial.setRxBufferSize(4096); Serial.begin(115200);
  lcd.begin(250000);                                                       // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  keys.holdKeys = ""; keys.start();                                        // every key acts at once
  strcpy(text, WELCOME); pages = doc.open(text); go(0);
}

void loop() {
  bool boot = digitalRead(0) == LOW;
  if (casio) {
    if (Serial.available()) { bool whole = false; while (Serial.available()) if (Serial.read() == 3) whole = true; if (whole) Serial.println("OK, but not shown: the calculator is in Casio mode. Come back, then send again."); }
    if (casioKeyHeld(KEY_CASIO) || boot) casioReturn();
    return;
  }
  readUsb();
  Keys::Event e;
  while (keys.next(e)) {
    bool again = e.kind == Keys::REPEAT;
    if (e.key == KEY_NEXT) { automatic = false; go(page + 1); }
    else if (e.key == KEY_BEFORE) { automatic = false; go(page - 1); }
    else if (again) continue;
    else if (e.key == KEY_ENDS) { automatic = false; go(page == pages - 1 ? 0 : pages - 1); }
    else if (e.key == KEY_AUTO) { automatic = !automatic; started = millis(); }
    else if (e.key == KEY_CASIO) { startCasio(); return; }
  }
  if (boot && !bootWas) bootSince = millis();
  if (boot && millis() - bootSince > 2000) { while (digitalRead(0) == LOW) delay(10); casioReturn(); }
  if (!boot && bootWas && millis() - bootSince > 20) { automatic = false; go(page + 1); }
  bootWas = boot;
  if (automatic && pages > 1 && !framed && millis() - started > SECONDS * 1000UL) go(page + 1);
  uint32_t now = millis();
  if (dirty) { dirty = false; doc.draw(page); lcd.display(); changed = now; unsure = true; }        // send only what changed: quick
  else if ((unsure && now - changed > 150) || now - lastFull > 2000) { unsure = false; lastFull = now; lcd.display(true); }   // repair lost data
  delay(8);
}
