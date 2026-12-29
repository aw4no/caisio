// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled.
// Heat flow problem 4 (a) and (b), full working on the Casio display.
// Pages change by themselves. BOOT button: short press = next page, hold = previous page.
#include <SPI.h>
#include <CasioST75256.h>
#include <math.h>
#include "driver/gpio.h"

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
const float PI_F = 3.14159265f;

// ---------- text with maths symbols ----------
// \1 theta  \2 mu  \3 pi  \4 Sigma  \5 omega  \6 infinity  \7 plus-minus  \10 degree  \11 lambda  \12 beta  \13 arrow    ^c raised, _c lowered
const uint8_t SYM[11][5] = {
  {0x3E,0x49,0x49,0x49,0x3E}, {0xFC,0x40,0x40,0x20,0x7C}, {0x04,0x7C,0x04,0x7C,0x04}, {0x63,0x55,0x49,0x41,0x63},
  {0x38,0x40,0x30,0x40,0x38}, {0x18,0x24,0x18,0x24,0x18}, {0x44,0x44,0x5F,0x44,0x44}, {0x06,0x09,0x09,0x06,0x00},
  {0x60,0x11,0x0E,0x30,0x40}, {0xFE,0x25,0x25,0x25,0x1A}, {0x08,0x08,0x2A,0x1C,0x08}};
const char TINY_C[] = "0123456789-+.xytnkABRi";
const uint8_t TINY[][3] = {                     // 3x5, bit 0 = top
  {31,17,31},{18,31,16},{29,21,23},{21,21,31},{7,4,31},{23,21,29},{31,21,29},{1,1,31},{31,21,31},{23,21,31},
  {4,4,4},{4,14,4},{0,16,0},{27,4,27},{19,12,3},{2,31,18},{30,2,28},{31,4,27},{30,5,30},{31,21,10},{31,5,26},{0,29,0}};

int tiny(int x, int y, char c, uint8_t col = 3) {
  const char *p = strchr(TINY_C, c);
  if (p && c) for (int i = 0; i < 3; i++) for (int j = 0; j < 5; j++) if (TINY[p - TINY_C][i] >> j & 1) lcd.drawPixel(x + i, y + j, col);
  return 4;
}
int text(int x, int y, const char *s, uint8_t col = 3) {
  for (; *s; s++) {
    uint8_t c = *s;
    if (c == '^' && s[1]) x += tiny(x, y - 2, *++s, col);
    else if (c == '_' && s[1]) x += tiny(x, y + 4, *++s, col);
    else if (c >= 1 && c <= 11) {
      for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (SYM[c - 1][i] >> j & 1) lcd.drawPixel(x + i, y + j, col);
      x += 6;
    } else { lcd.drawChar(x, y, c, col, -1, 1); x += 6; }
  }
  return x;
}
int textf(int x, int y, const char *f, ...) {
  char b[48]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
  return text(x, y, b);
}

void title(const char *s) { lcd.fillRect(0, 0, 192, 10, 3); text(3, 1, s, 0); }
void box(int x, int y, int w, int h) { lcd.drawRect(x, y, w, h); }

void pProblem(float) {
  title("4. Heat flow problem");
  text(4, 14, "u_t = 3u_x_x      0<x<\3, t>0");
  text(4, 27, "u(0,t) = u(\3,t) = 0");
  text(4, 40, "u(x,0) = f(x)");
  text(4, 53, "\12=3, L=\3");
}
void pSeparate(float) {
  title("Step 1: separate variables");
  text(4, 14, "Let u = X(x)T(t). Then");
  text(4, 27, "XT' = 3X\"T");
  text(4, 45, "T'"); lcd.drawFastHLine(3, 53, 14); text(4, 55, "3T"); text(22, 50, "=");
  text(34, 45, "X\""); lcd.drawFastHLine(33, 53, 14); text(37, 55, "X"); text(52, 50, "= -\11  (constant)");
}
void pSpace(float) {
  title("Step 2: solve for X");
  text(4, 14, "X\"+\11X=0,  X(0)=X(\3)=0");
  text(4, 27, "\11=0 or \11<0 gives only X=0");
  text(4, 40, "\11=k^2: X=sin kx, sin k\3=0");
  text(4, 53, "\13 \11=n^2, X_n=sin nx, n=1,2..");
}
void pTime(float) {
  title("Step 3: solve for T");
  text(4, 15, "T' = -3\11T = -3n^2T");
  int x = text(4, 32, "\13 T_n = e"); for (const char *p = "-3n2t"; *p; p++) x += tiny(x, *p == '2' ? 26 : 29, *p);
  text(4, 48, "Big n dies out fastest");
}
void pGeneral(float) {
  title("Step 4: add them up");
  int x = text(4, 16, "u(x,t) = \4 c_n e"); for (const char *p = "-3n2t"; *p; p++) x += tiny(x, *p == '2' ? 10 + 1 : 13, *p);
  text(x + 4, 16, "sin nx");
  text(4, 32, "At t=0:  \4 c_n sin nx = f(x)");
  text(4, 48, "f is already sines \13 match c_n");
}
void pCoefA(float) {
  title("(a) Match the coefficients");
  text(4, 13, "f = sin3x + 5sin7x - 2sin13x");
  text(4, 26, "c_3=1     3(3^2)=27");
  text(4, 38, "c_7=5     3(7^2)=147");
  text(4, 50, "c_1_3=-2   3(13^2)=507");
}
void pAnswerA(float) {
  title("(a) Answer");
  box(2, 13, 188, 49);
  text(8, 20, "u(x,t) = e^-^2^7^t sin 3x");
  text(50, 34, "+ 5e^-^1^4^7^t sin 7x");
  text(50, 48, "- 2e^-^5^0^7^t sin 13x");
}
void pCoefB(float) {
  title("(b) Match the coefficients");
  text(4, 13, "f = sin4x + 3sin6x - sin10x");
  text(4, 26, "c_4=1     3(4^2)=48");
  text(4, 38, "c_6=3     3(6^2)=108");
  text(4, 50, "c_1_0=-1   3(10^2)=300");
}
void pAnswerB(float) {
  title("(b) Answer");
  box(2, 13, 188, 49);
  text(8, 20, "u(x,t) = e^-^4^8^t sin 4x");
  text(50, 34, "+ 3e^-^1^0^8^t sin 6x");
  text(50, 48, "- e^-^3^0^0^t sin 10x");
}

// live graph of u(x,t): grey = start, black = now, bars = how much of each sine is left
void graph(float s, const char *name, const int *n, const float *c, float scale) {
  float q = fmodf(s, 11), k = constrain((q - 1.2f) / 8, 0.0f, 1.0f), t = 0.05f * k * k;
  const int Y0 = 31, W = 128;
  lcd.drawFastHLine(0, Y0, W + 1, 1); lcd.drawFastVLine(0, 0, 63, 1); lcd.drawFastVLine(W, 0, 63, 1);
  int a = 0, b = 0;
  for (int i = 0; i <= W; i++) {
    float x = i * PI_F / W, u0 = 0;
    for (int m = 0; m < 3; m++) u0 += c[m] * sinf(n[m] * x);
    int y0 = Y0 - lroundf(u0 * scale);
    if (i) lcd.drawLine(i - 1, a, i, y0, 1);
    a = y0;
  }
  for (int i = 0; i <= W; i++) {
    float x = i * PI_F / W, u = 0;
    for (int m = 0; m < 3; m++) u += c[m] * sinf(n[m] * x) * expf(-3.0f * n[m] * n[m] * t);
    int y = Y0 - lroundf(u * scale); if (i) lcd.drawLine(i - 1, b, i, y); b = y;
  }
  text(133, 1, name); textf(133, 11, "t=%.4f", t);
  for (int m = 0; m < 3; m++) {
    int x = 137 + m * 17, h = lroundf(24 * expf(-3.0f * n[m] * n[m] * t));
    lcd.drawRect(x, 23, 9, 26, 1); lcd.fillRect(x + 1, 48 - h, 7, h, 3);
    char d[4]; snprintf(d, sizeof d, "%d", n[m]); int tx = x + (n[m] < 10 ? 3 : 1); for (char *p = d; *p; p++) tx += tiny(tx, 51, *p);
  }
}
void pGraphA(float s) { static const int n[3] = {3, 7, 13}; static const float c[3] = {1, 5, -2}; graph(s, "(a) u(x,t)", n, c, 3.7f); }
void pGraphB(float s) { static const int n[3] = {4, 6, 10}; static const float c[3] = {1, 3, -1}; graph(s, "(b) u(x,t)", n, c, 6.2f); }

typedef void (*Page)(float);
const Page PAGES[] = {pProblem, pSeparate, pSpace, pTime, pGeneral, pCoefA, pAnswerA, pGraphA, pCoefB, pAnswerB, pGraphB};
const int COUNT = sizeof PAGES / sizeof PAGES[0];
const uint8_t SECONDS[COUNT] = {8, 11, 13, 10, 12, 12, 10, 11, 12, 10, 11};   // time on each page, change as you like
int page = 0; uint32_t started = 0, pressed = 0; bool wasDown = false, held = false;

void turn(int d) { page = (page + d + COUNT) % COUNT; started = millis(); }

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);     // Casio chip off
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // same as the test that worked
  pinMode(0, INPUT_PULLUP);
  delay(200);
  lcd.begin(250000);                                                   // slower and softer signals for long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  started = millis();
}

void loop() {
  uint32_t now = millis();
  bool down = digitalRead(0) == LOW;
  if (down && !wasDown) { pressed = now; held = false; }
  if (down && !held && now - pressed > 600) { held = true; turn(-1); }
  if (!down && wasDown && !held && now - pressed > 20) turn(1);
  wasDown = down;
  if (!down && now - started > SECONDS[page] * 1000UL && now >= started) turn(1);
  lcd.clear();
  PAGES[page]((millis() - started) / 1000.0f);
  if (page != 7 && page != 10) {                    // page number in the title bar
    char s[8]; snprintf(s, sizeof s, "%d-%d", page + 1, COUNT);
    int x = 190 - 4 * strlen(s); for (char *p = s; *p; p++) x += tiny(x, 2, *p, 0);
  }
  static int lastPage = -1, repeats = 0; static uint32_t lastFull = 0;     // the screen cannot report lost data,
  if (page != lastPage) { lastPage = page; repeats = 2; }                  // so send everything twice on a new page
  bool full = repeats > 0 || millis() - lastFull > 1000;                   // and again every second to repair it
  if (full) { lastFull = millis(); if (repeats) repeats--; }
  lcd.display(full);
  delay(15);
}
