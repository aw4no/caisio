// Start here when you make a new screen. Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
// Pages change by themselves. BOOT button: tap = next, hold = back.
// Each page is one function that draws the whole screen for time t (seconds since the page opened).
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "MathText.h"

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
MathText m(lcd);

// ---------- your pages ----------
void pageText(float) {                          // text page: title bar, then rows at y = 14, 27, 40, 53
  m.title("Quadratic formula", 1, 3);
  m.text(4, 16, "ax^2 + bx + c = 0");
  int x = m.text(4, 41, "x = ");
  lcd.drawFastHLine(x, 44, 76); m.text(x + 2, 33, "-b±"); m.root(x + 21, 34, "b^2-4ac"); m.text(x + 32, 47, "2a");
}
void pageMaths(float) {                         // taller maths needs fewer rows
  m.title("Integral and fraction", 2, 3);
  int x = m.integral(6, 16, 20, "0", "π");
  x = m.text(x, 23, "sin θ dθ = 2");
  m.text(120, 23, "∂u"); m.fraction(118, 48, "Δy", "Δx"); m.text(4, 45, "slope  σ≈0.5  λ≥0");
}
void pageGraph(float t) {                       // graph on the left (0..128), numbers on the right (133..191)
  const int Y0 = 31, W = 128;
  lcd.drawFastHLine(0, Y0, W + 1, 2); lcd.drawFastVLine(W, 0, 63, 2);
  int old = Y0;
  for (int i = 0; i <= W; i++) {
    int y = Y0 - lroundf(24 * sinf(i * 0.1f - t * 2) * expf(-i * 0.012f));
    if (i) lcd.drawLine(i - 1, old, i, y);
    old = y;
  }
  m.text(133, 2, "e^{-ax}sin"); m.textf(133, 16, "t=%.1f s", t);
}

typedef void (*Page)(float);
const Page PAGES[] = {pageText, pageMaths, pageGraph};
const uint8_t SECONDS[] = {8, 8, 10};           // one number per page
// ---------- nothing below needs changing ----------
const int COUNT = sizeof PAGES / sizeof PAGES[0];
static_assert(sizeof SECONDS == COUNT, "SECONDS needs one number per page");
int page = 0; uint32_t started = 0, pressed = 0; bool wasDown = false, held = false;

void turn(int d) { page = (page + d + COUNT) % COUNT; started = millis(); }

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // optional screen power wire
  pinMode(0, INPUT_PULLUP);
  delay(200);
  lcd.begin(1000000);
  started = millis();
}

void loop() {
  uint32_t now = millis();
  bool down = digitalRead(0) == LOW;
  if (down && !wasDown) { pressed = now; held = false; }
  if (down && !held && now - pressed > 600) { held = true; turn(-1); }
  if (!down && wasDown && !held && now - pressed > 20) turn(1);
  wasDown = down;
  if (!down && millis() - started > SECONDS[page] * 1000UL) turn(1);
  lcd.clear();
  PAGES[page]((millis() - started) / 1000.0f);
  lcd.display();                                // sends only what changed
  delay(15);
}
