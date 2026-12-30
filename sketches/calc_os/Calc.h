// Calc - the framework: keys, screen, menus, mode switching and USB, so an app only has to draw and react. MIT licence.
// To add a feature, copy App_Template.h and read docs/FRAMEWORK.md. This file should rarely need a change.
#pragma once
#include <SPI.h>
#include <CasioST75256.h>
#include <Preferences.h>
#include <functional>
#include <math.h>
#include "driver/gpio.h"
#include "MathText.h"
#include "Keys.h"
#include "CasioMode.h"
#include "Expr.h"

// ---------- what an app can do ----------
class App {
 public:
  explicit App(const char *appName) : name(appName) {}
  virtual ~App() {}
  const char *const name;                 // shown in the menu: 8 letters or fewer
  virtual void open() {}                  // the app was chosen in the menu
  virtual void draw() = 0;                // draw everything. The screen is already empty. Do not call lcd.display()
  virtual void key(char k) {}             // a key was pressed: '0' to '9', '.', '+', '-', '*', '/' or KEY_...
  virtual void tick() {}                  // called about 100 times a second. Never wait or loop for long here
  virtual bool text(const char *s) { return false; }   // text came over USB. Return true to accept it: the app then opens
  virtual void erase() {}                 // the user swaps to the normal calculator: forget anything received
};

// ---------- a line the user types ----------
class Editor {
 public:
  char s[100] = "";
  void clear() { s[0] = 0; }
  void insert(const char *t) { if (strlen(s) + strlen(t) < sizeof s) strcat(s, t); }
  void back() { int n = strlen(s); if (n) s[tokenBefore(n)] = 0; }
  bool key(char k);                       // returns true if it used the key
  void draw(int x, int y, int room = 184, uint8_t color = 3, bool cursor = true);
  static void pretty(const char *from, char *out, size_t size);     // "2*sqrt(x)^2" becomes "2×√(x)^{2}" for m.text()
 private:
  static void convert(const char *p, const char *end, bool raised, char *out, size_t &n, size_t size);
  int tokenBefore(int n) const {
    static const char *const T[] = {"asin(", "acos(", "atan(", "sqrt(", "sin(", "cos(", "tan(", "log(", "abs(", "ln(", "Ans", "pi"};
    for (const char *t : T) { int k = strlen(t); if (n >= k && !strcmp(s + n - k, t)) return n - k; }
    return n - 1;
  }
};

// ---------- the framework ----------
class Calc {
 public:
  SPIClass spi{FSPI};
  CasioST75256 lcd{10, 9, 8, 12, 11, &spi};      // CS, A0, RSTB, CLK, SDA. Draw with lcd.drawLine, lcd.drawPixel ...
  MathText m{lcd};                               // and with m.text, m.mathCentered ... Colours: 0 empty, 1, 2, 3 black
  bool degrees = false, repeating = false;       // angle setting; true while key() is called by a key held down
  double ans = 0;

  // --- for apps ---
  void redraw() { dirty = true; }                                                   // ask for draw() soon
  void home() { overlay = under = NONE; app = nullptr; dirty = true; }
  void open(App &a) { overlay = under = NONE; app = &a; dirty = true; a.open(); }
  void title(const char *s) { m.title(s); m.small(178, 2, degrees ? "DEG" : "RAD", 0); }
  void message(const char *s, int ms = 1500) { snprintf(note, sizeof note, "%s", s); noteUntil = millis() + ms; noteOn = true; dirty = true; }
  // A menu on the number keys. The answer is the place in the list, from 0. Going back calls nothing.
  void choose(const char *heading, const char *const *items, int count, std::function<void(int)> then) { under = overlay == NUMBER ? NUMBER : NONE; overlay = CHOOSE; dirty = true; snprintf(title2, sizeof title2, "%s", heading); list = items; listCount = count; first = 0; picked = then; }
  // Asks for a number. The user may type a sum. Going back calls nothing.
  void askNumber(const char *question, std::function<void(double)> then) { under = NONE; overlay = NUMBER; dirty = true; problem[0] = 0; snprintf(title1, sizeof title1, "%s", question); editor.clear(); entered = then; }
  // Numbers and settings that stay when the power is off. Each app has its own names.
  void save(const char *key, double v) { char k[12]; prefs.putDouble(hash(key, k), v); }
  double load(const char *key, double otherwise) { char k[12]; return prefs.getDouble(hash(key, k), otherwise); }
  void contrast(int v) { vop = constrain(v, 100, 146); lcd.setVop(vop); prefs.putDouble("vop", vop); dirty = true; }
  int contrast() const { return vop; }
  void casio();                                                                     // swap to the normal calculator

  // --- for calc_os.ino ---
  void begin(App *const *list, int count) {
    digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);                 // calculator's own chip off, always first
    delay(200);
    for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }           // optional screen power wire
    pinMode(0, INPUT_PULLUP); Serial.setRxBufferSize(4096); Serial.begin(115200);
    apps = list; appCount = count; prefs.begin("calc", false); degrees = prefs.getDouble("deg", 0) != 0; vop = constrain((int)prefs.getDouble("vop", 123), 100, 146);
    startEsp32(); message("Modified calculator. Not for exams.", 1500);
  }
  void setDegrees(bool on) { degrees = on; prefs.putDouble("deg", on); dirty = true; }
  void run();

 private:
  enum Overlay : uint8_t { NONE, CHOOSE, NUMBER };
  static const int MAX_TEXT = 16000;
  App *const *apps = nullptr; int appCount = 0; App *app = nullptr;
  Keys keys; Preferences prefs; int vop = 123;
  bool dirty = true, inCasio = false, noteOn = false, unsure = false; uint32_t noteUntil = 0, changed = 0, lastFull = 0;
  char note[48] = "", title1[34] = "", title2[34] = "";
  Overlay overlay = NONE, under = NONE; App *textApp = nullptr; const char *const *list = nullptr; int listCount = 0, first = 0, menuFirst = 0;
  std::function<void(int)> picked; std::function<void(double)> entered; Editor editor; char problem[34] = "";
  char text[MAX_TEXT + 1], in[MAX_TEXT + 1]; int got = 0; bool framed = false, full = false; uint32_t lastByte = 0;
  bool bootWas = false, bootHeld = false; uint32_t bootSince = 0;

  const char *hash(const char *key, char *out) { uint32_t h = 2166136261u; for (const char *p = app ? app->name : ""; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u; h *= 16777619u; for (; *key; key++) h = (h ^ (uint8_t)*key) * 16777619u; snprintf(out, 12, "n%08x", (unsigned)h); return out; }

  void startEsp32() {
    digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW); delay(200);
    lcd.begin(250000);                                                              // slow, gentle signals suit long wires
    for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
    lcd.setVop(vop); keys.start(); home();
  }
  // Up to 9 choices, in the same places as the number keys. With more than 9, key 9 turns the page.
  int menuCount() const { return overlay == CHOOSE ? listCount : appCount + 1; }
  const char *menuItem(int i) const { return overlay == CHOOSE ? list[i] : i < appCount ? apps[i]->name : "Casio"; }
  int &menuStart() { return overlay == CHOOSE ? first : menuFirst; }
  void drawMenu(const char *h) {
    title(h); int n = menuCount(), start = menuStart(); bool more = n > 9;
    for (int k = 0; k < 9; k++) {
      int x = k % 3 * 64, y = 11 + (2 - k / 3) * 17, i = start + k; const char *s = more && k == 8 ? "more" : i < n ? menuItem(i) : nullptr;
      if (!s) continue;
      char d[2] = {(char)('1' + k), 0}; m.small(x + 3, y + 6, d, 2);
      if (m.width(s) <= 53) m.text(x + 10, y + 5, s); else m.small(x + 10, y + 6, s);
    }
    for (int i = 1; i < 3; i++) { lcd.drawFastVLine(i * 64 - 1, 11, 51, 1); lcd.drawFastHLine(0, 10 + i * 17, 192, 1); }
  }
  void menuKey(char k) {
    int n = menuCount(), &start = menuStart(); bool more = n > 9;
    if (overlay == CHOOSE && (k == '0' || k == KEY_DELETE || k == KEY_AC)) { overlay = under; under = NONE; dirty = true; return; }
    if (k < '1' || k > '9') return;
    int i = k - '1'; if (more && i == 8) { start = start + 8 < n ? start + 8 : 0; dirty = true; return; }
    if ((i += start) >= n) return;
    if (overlay == CHOOSE) { auto then = picked; overlay = under; under = NONE; dirty = true; if (then) then(i); }
    else if (i < appCount) open(*apps[i]); else casio();
  }
  void drawNumber() {
    title(title1); editor.draw(4, 26); m.small(4, 42, problem[0] ? problem : "", 3);
    m.small(4, 55, "x10^: symbols   hold x10^: OK   hold .: delete", 2);
  }
  void numberKey(char k) {
    problem[0] = 0; dirty = true;
    if (k == KEY_EXE) { double v; const char *e = Expr::eval(editor.s, 0, ans, degrees, v); if (e) { snprintf(problem, sizeof problem, "%s", e); return; } auto then = entered; overlay = NONE; if (then) then(v); return; }
    if (!editor.s[0] && (k == KEY_DELETE || k == KEY_AC)) { overlay = NONE; return; }
    editor.key(k);
  }
  void handle(char k) {
    if (noteOn) { noteOn = false; dirty = true; }
    if (overlay == CHOOSE || (overlay == NONE && !app)) { if (!repeating) menuKey(k); }
    else if (overlay == NUMBER) numberKey(k);
    else app->key(k);
  }
  void receive() {                                                                  // a whole text has arrived over USB
    in[got] = 0; memcpy(text, in, got + 1); got = 0; framed = false; bool taken = false;
    for (int i = 0; i < appCount && !taken; i++) if (apps[i]->text(text)) { taken = true; overlay = under = NONE; app = textApp = apps[i]; dirty = true; }
    if (!taken) Serial.println("OK, received, but no app wanted it");
    if (full) Serial.println("Too long: the end was cut off.");
    full = false;
  }
  void readUsb() {
    while (Serial.available()) {
      int c = Serial.read(); if (c < 0) break;
      lastByte = millis();
      if (c == 2) { got = 0; framed = true; full = false; } else if (c == 3) receive();
      else if (c >= 14 && c <= 16) { if (app && app == textApp && overlay == NONE) app->key(c == 14 ? '6' : c == 15 ? '4' : '5'); }   // Next, Back and Auto on the send page
      else if (got < MAX_TEXT) in[got++] = (char)c; else full = true;
    }
    if (got && !framed && millis() - lastByte > 400) receive();
    if (framed && millis() - lastByte > 5000) { framed = false; got = 0; }
  }
  void paint() {
    if (noteOn && (int32_t)(millis() - noteUntil) > 0) { noteOn = false; dirty = true; }
    uint32_t now = millis();
    if (dirty) {
      dirty = false; lcd.clear();
      if (noteOn) { lcd.drawRoundRect(2, 20, 188, 23, 4); if (m.width(note) < 182) m.centered(28, note); else m.small(6, 29, note); }
      else if (overlay == CHOOSE) drawMenu(title2); else if (overlay == NUMBER) drawNumber(); else if (app) app->draw(); else drawMenu("Menu");
      lcd.display(); changed = now; unsure = true;
    } else if ((unsure && now - changed > 150) || now - lastFull > 2000) { unsure = false; lastFull = now; lcd.display(true); }   // repairs lost data
  }
};
inline Calc calc;


// ---------- the main loop ----------
inline void Calc::casio() {
  for (int i = 0; i < appCount; i++) apps[i]->erase();                              // received answers are not kept: not for exams
  memset(text, 0, sizeof text); memset(in, 0, sizeof in); got = 0; framed = false; textApp = nullptr; overlay = under = NONE; app = nullptr; noteOn = false;
  lcd.clear(); m.title("Casio mode"); m.text(4, 16, "Press ON to start it."); m.text(4, 32, "To come back: hold 9"); m.text(4, 45, "for 2 seconds.");
  lcd.display(true); lcd.display(true); delay(1200); while (keys.anyDown()) delay(10);
  keys.stop(); casioStart(spi); inCasio = true;
}
inline void Calc::run() {
  bool boot = digitalRead(0) == LOW;
  if (inCasio) {
    while (Serial.available()) Serial.read();
    if (casioNineHeld() || boot) { inCasio = false; startEsp32(); while (digitalRead(0) == LOW) delay(10); bootWas = false; }
    return;
  }
  if (boot && !bootWas) { bootSince = millis(); bootHeld = false; }                  // BOOT: tap = menu, hold = normal calculator
  if (boot && !bootHeld && millis() - bootSince > 900) { bootHeld = bootWas = true; casio(); return; }
  if (!boot && bootWas && !bootHeld && millis() - bootSince > 20) home();
  bootWas = boot;
  readUsb();
  Keys::Event e;
  while (keys.next(e)) {
    repeating = e.kind == Keys::REPEAT;
    if (e.kind != Keys::HOLD) handle(e.key);
    else if (e.key == '0') home(); else if (e.key == '9') { casio(); return; }
    else handle(e.key == '.' ? KEY_DELETE : KEY_EXE);                                // hold . = delete, hold x10^ = EXE
    repeating = false;
  }
  if (app && overlay == NONE && !noteOn) app->tick();
  paint(); delay(8);
}

// ---------- the typing line ----------
inline bool Editor::key(char k) {
  static const char *const SHOW[] = {"+", "−", "×", "÷", "(", ")", "^", "√", "sin", "cos", "tan", "ln", "log", "x", "π", "Ans", "sin⁻¹", "cos⁻¹", "tan⁻¹", "e", "×10^", "!", "|x|", "clear"};
  static const char *const PUT[] = {"+", "-", "*", "/", "(", ")", "^", "sqrt(", "sin(", "cos(", "tan(", "ln(", "log(", "x", "pi", "Ans", "asin(", "acos(", "atan(", "e", "E", "!", "abs(", ""};
  if ((k >= '0' && k <= '9') || strchr("+-*/.", k)) { char t[2] = {k, 0}; insert(t); }
  else if (k == KEY_VARIABLE) insert("x");
  else if (k == KEY_DELETE) back();
  else if (k == KEY_AC) clear();
  else if (k == KEY_INSERT || k == KEY_SHIFT || k == KEY_CATALOG) calc.choose("Symbols", SHOW, 24, [this](int i) { if (PUT[i][0]) insert(PUT[i]); else clear(); });
  else return false;
  calc.redraw(); return true;
}
inline void Editor::convert(const char *p, const char *end, bool raised, char *out, size_t &n, size_t size) {
  auto put = [&](const char *t) { size_t k = strlen(t); if (n + k + 1 < size) { memcpy(out + n, t, k); n += k; } };
  auto letters = [](char c) { return c >= 'a' && c <= 'z'; };
  while (p < end) {
    if ((*p == '^' || *p == 'E') && !raised && p + 1 < end) {              // find how far the power goes
      const char *q = p + 1; if (*q == '-') q++;
      if (q < end && letters(*q)) { if (*q == 'x' || *q == 'e') q++; else { while (q < end && letters(*q)) q++; } }
      else if (q < end && !strncmp(q, "Ans", 3)) q += 3;
      else while (q < end && ((*q >= '0' && *q <= '9') || *q == '.')) q++;
      if (q < end && *q == '(' && *p == '^' && (q == p + 1 || q[-1] == '-' || (letters(q[-1]) && q - p > 2))) { int d = 0; for (; q < end; q++) { if (*q == '(') d++; else if (*q == ')' && !--d) { q++; break; } } }
      if (q > p + 1) { put(*p == 'E' ? "×10^{" : "^{"); convert(p + 1, q, true, out, n, size); put("}"); p = q; continue; }
    }
    static const char *const A[] = {"asin", "acos", "atan", "sqrt", "pi", "*", "/", "-", "E"}, *const B[] = {"sin⁻¹", "cos⁻¹", "tan⁻¹", "√", "π", "×", "÷", "−", "×10^"};
    int i = 0; while (i < 9 && strncmp(p, A[i], strlen(A[i]))) i++;
    if (i < 9) { put(raised && i == 7 ? "-" : B[i]); p += strlen(A[i]); } else { char t[2] = {*p++, 0}; put(t); }
  }
}
inline void Editor::pretty(const char *from, char *out, size_t size) { size_t n = 0; convert(from, from + strlen(from), false, out, n, size); out[n] = 0; }
inline void Editor::draw(int x, int y, int room, uint8_t color, bool cursor) {
  char b[300]; int from = 0, length = strlen(s); pretty(s, b, sizeof b);
  while (calc.m.width(b) > room && from < length) {                                   // long line: show its end, from a whole word
    from++; while (s[from] >= 'a' && s[from] <= 'z' && s[from - 1] >= 'a' && s[from - 1] <= 'z') from++;
    pretty(s + from, b, sizeof b);
  }
  int e = calc.m.text(x, y, b, color); if (cursor) calc.lcd.drawFastVLine(e + 1, y - 1, 9, 3);
}
