// MathText - clean maths on the 192 x 63 screen. MIT licence.
//
// 1) LaTeX, for anything stacked. Use R"(...)" so backslashes need no doubling:
//      m.mathCentered(36, R"(\int_0^\infty e^{-x^2}\,dx = \frac{\sqrt{\pi}}{2})");   centred on row 36
//      x = m.math(4, 20, R"(\ddot{\theta} + \frac{g}{L}\sin\theta = 0)");            like text(): y is the top of a capital
// 2) Plain lines of text. Type symbols directly:
//      m.text(4, 14, "u_t = 3u_{xx}   0<x<π");      _x or _{xx} lowers,  ^2 or ^{-3t} raises
//
// A symbol or command it does not know shows as an empty box and raises problems(). See docs/MATHS_SYMBOLS.md.
#pragma once
#include <CasioST75256.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "MathSymbols.h"

class MathText {
 public:
  struct Box { int w, up, dn; };                    // width, rows above and rows below the baseline row
  explicit MathText(CasioST75256 &screen) : lcd(screen) {}

  // ---------- LaTeX ----------
  // Draws s so that a capital letter would start at row y. Returns the x just after it.
  int math(int x, int y, const char *s, uint8_t color = 3) { return x + run(s, x, y + 6, 0, color, true).w; }
  // Centres s on the screen, with its middle on row yMiddle. Uses the small font if the normal one is too wide or tall.
  void mathCentered(int yMiddle, const char *s, uint8_t color = 3) {
    int lv = 0; Box b = mathBox(s);
    if (b.w > 191 || b.up + b.dn + 1 > 62) { lv = 1; b = mathBox(s, 1); }
    run(s, (192 - b.w) / 2, yMiddle + (b.up - b.dn) / 2, lv, color, true);
  }
  void mathSmall(int x, int y, const char *s, uint8_t color = 3) { run(s, x, y + 4, 1, color, true); }
  Box mathBox(const char *s, int small = 0) { int p = bad; Box b = run(s, 0, 0, small, 0, false); bad = p; return b; }
  int problems() const { return bad; }              // unknown commands, missing symbols and clipped formulas so far
  const char *lastProblem() const { return unknown; }

  // ---------- plain text ----------
  int text(int x, int y, const char *s, uint8_t color = 3) { return plain(x, y, s, color, true); }
  int textf(int x, int y, const char *format, ...) __attribute__((format(printf, 4, 5))) {
    char b[80]; va_list a; va_start(a, format); vsnprintf(b, sizeof b, format, a); va_end(a);
    return text(x, y, b);
  }
  int raw(int x, int y, const char *s, uint8_t color = 3, bool draw = true) {     // no _ or ^ handling
    while (*s) x += glyph(next(s), x, y + 6, 0, color, draw).w; return x;
  }
  int width(const char *s) { return plain(0, 0, s, 0, false); }
  void centered(int y, const char *s, uint8_t color = 3) { text((192 - width(s)) / 2, y, s, color); }
  int small(int x, int y, const char *s, uint8_t color = 3) { while (*s) x += glyph(next(s), x, y + 4, 1, color, true).w; return x; }

  // Black title bar with the page number on the right.
  void title(const char *s, int page = 0, int pages = 0) {
    lcd.fillRect(0, 0, 192, 10, 3); text(3, 1, s, 0);
    if (pages) { char b[24]; snprintf(b, sizeof b, "%d/%d", page, pages); small(190 - 4 * (int)strlen(b), 2, b, 0); }
  }
  // Fraction whose bar is at yBar. Needs 9 px above and 9 px below. Text beside it goes at yBar - 3.
  int fraction(int x, int yBar, const char *top, const char *bottom, uint8_t color = 3) {
    int a = width(top), b = width(bottom), w = (a > b ? a : b) + 2;
    text(x + (w - a) / 2 + 1, yBar - 8, top, color); lcd.drawFastHLine(x, yBar, w, color); text(x + (w - b) / 2 + 1, yBar + 2, bottom, color);
    return x + w + 3;
  }
  int root(int x, int y, const char *s, uint8_t color = 3) {
    int w = width(s);
    lcd.drawLine(x, y + 4, x + 2, y + 7, color); lcd.drawLine(x + 2, y + 7, x + 5, y - 2, color); lcd.drawFastHLine(x + 5, y - 2, w + 2, color);
    text(x + 7, y, s, color); return x + w + 10;
  }
  // Tall integral sign with small limits. Text beside it goes at about y + height / 2 - 3.
  int integral(int x, int y, int height, const char *low, const char *high) {
    integralSign(x, y, height, 3);
    int a = small(x + 8, y - 1, high), b = small(x + 5, y + height - 4, low); return (a > b ? a : b) + 1;
  }
  void box(int x, int y, int w, int h) { lcd.drawRect(x, y, w, h); }
  void arrow(float x0, float y0, float x1, float y1, uint8_t color = 3) {
    lcd.drawLine(lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1), color);
    float a = atan2f(y1 - y0, x1 - x0);
    for (int k = -1; k <= 1; k += 2) lcd.drawLine(lroundf(x1), lroundf(y1), lroundf(x1 + 4 * cosf(a + k * 2.6f)), lroundf(y1 + 4 * sinf(a + k * 2.6f)), color);
  }

 private:
  enum Kind : uint8_t { ORD, BINARY, REL, OPEN, CLOSE, PUNCT, OP };           // decides the gaps around a symbol
  struct Command { const char *name; uint16_t code; uint8_t kind; };
  static const int MAX_COLS = 10, MAX_ROWS = 8, MAX_DEPTH = 20;
  CasioST75256 &lcd;
  int bad = 0, depth = 0; char unknown[24] = "";
  bool bold = false, words = false;                 // \mathbf, and \text where spaces count

  static int imax(int a, int b) { return a > b ? a : b; }
  static Box beside(Box a, Box b) { return {a.w + b.w, imax(a.up, b.up), imax(a.dn, b.dn)}; }

  static uint16_t next(const char *&s) {            // one UTF-8 character
    uint8_t c = *s; if (!c) return 0; s++;          // never step past the end
    if (c >= 0xF0 && s[0] && s[1] && s[2]) { s += 3; return 0xFFFD; }
    if (c >= 0xE0 && s[0] && s[1]) { uint16_t v = (c & 15) << 12 | (s[0] & 63) << 6 | (s[1] & 63); s += 2; return v; }
    if (c >= 0xC0 && s[0]) { uint16_t v = (c & 31) << 6 | (s[0] & 63); s++; return v; }
    return c;
  }
  template <class G, int N> static const G *find(const G (&t)[N], uint16_t code) {
    int a = 0, b = N - 1;
    while (a <= b) { int m = (a + b) / 2; if (t[m].code == code) return &t[m]; if (t[m].code < code) a = m + 1; else b = m - 1; }
    return nullptr;
  }
  // One character with its baseline on row `base`. lv 0 = normal, 1 = small.
  Box glyph(uint16_t c, int x, int base, int lv, uint8_t color, bool d) {
    if (!c) return {0, 0, 0};
    if (c == ' ' || c == 0xA0) return {lv ? 4 : 6, 0, 0};
    const uint8_t *r = nullptr; int n = 12, line = 9;
    if (lv) if (const SmallGlyph *g = find(SMALL_GLYPHS, c)) { r = g->row; n = 6; line = 4; }
    if (!r && c < 128 && c != 'V' && c != '|') {                            // normal letters use the library's own 5 x 7 font
      if (d) lcd.drawChar(x, base - 6, (char)c, color, -1, 1);
      if (d && bold) lcd.drawChar(x + 1, base - 6, (char)c, color, -1, 1);
      return {bold ? 7 : 6, strchr("acegmnopqrsuvwxyz", c) ? 4 : 6, strchr("gpqy,;", c) ? 1 : 0};
    }
    if (!r) if (const BigGlyph *g = find(BIG_GLYPHS, c)) r = g->row;
    if (!r) { bad++; snprintf(unknown, sizeof unknown, "U+%04X", c); if (d) lcd.drawRect(x, base - (lv ? 4 : 6), lv ? 3 : 5, lv ? 5 : 7, color); return {lv ? 4 : 6, lv ? 4 : 6, 0}; }
    int up = 0, dn = 0, w = 0;
    for (int j = 0; j < n; j++) if (r[j]) {
      up = imax(up, line - j); dn = imax(dn, j - line);
      for (int i = 0; i < 8; i++) if (r[j] >> (7 - i) & 1) { w = imax(w, i + 1); if (d) { lcd.drawPixel(x + i, base + j - line, color); if (bold) lcd.drawPixel(x + i + 1, base + j - line, color); } }
    }
    return {imax(w + 1, lv ? 4 : 6) + (bold ? 1 : 0), up, dn};
  }
  int plain(int x, int y, const char *s, uint8_t color, bool d) {
    while (*s) {
      uint16_t c = next(s);
      if ((c == '^' || c == '_') && *s) {
        int base = c == '^' ? y + 2 : y + 8;
        if (*s == '{') { s++; while (*s && *s != '}') x += glyph(next(s), x, base, 1, color, d).w; if (*s) s++; }
        else x += glyph(next(s), x, base, 1, color, d).w;
      } else x += glyph(c, x, y + 6, 0, color, d).w;
    }
    return x;
  }

  // ---------- shapes that stretch ----------
  void integralSign(int x, int y, int h, uint8_t color) {
    lcd.drawFastVLine(x + 3, y + 2, h - 4, color); lcd.drawPixel(x + 4, y + 1, color); lcd.drawPixel(x + 5, y, color); lcd.drawPixel(x + 6, y + 1, color);
    lcd.drawPixel(x + 2, y + h - 2, color); lcd.drawPixel(x + 1, y + h - 1, color); lcd.drawPixel(x, y + h - 2, color);
  }
  // A bracket from row t to row b. Always 5 px wide, including its gaps.
  int fence(uint16_t c, int x, int t, int b, uint8_t color, bool d) {
    if (c == '.') return 0;
    if (!d) return 5;
    int m = (t + b) / 2, h = b - t; x++;
    auto V = [&](int xx, int a, int z) { if (z >= a) lcd.drawFastVLine(xx, a, z - a + 1, color); };
    switch (c) {
      case '(': V(x, t + 2, b - 2); lcd.drawPixel(x + 1, t + 1, color); lcd.drawPixel(x + 1, b - 1, color); lcd.drawPixel(x + 2, t, color); lcd.drawPixel(x + 2, b, color); break;
      case ')': V(x + 2, t + 2, b - 2); lcd.drawPixel(x + 1, t + 1, color); lcd.drawPixel(x + 1, b - 1, color); lcd.drawPixel(x, t, color); lcd.drawPixel(x, b, color); break;
      case '[': case 0x230A: case 0x2308: V(x, t, b); if (c != 0x230A) lcd.drawFastHLine(x, t, 3, color); if (c != 0x2308) lcd.drawFastHLine(x, b, 3, color); break;
      case ']': case 0x230B: case 0x2309: V(x + 2, t, b); if (c != 0x230B) lcd.drawFastHLine(x, t, 3, color); if (c != 0x2309) lcd.drawFastHLine(x, b, 3, color); break;
      case '{': V(x + 1, t + 1, m - 1); V(x + 1, m + 1, b - 1); lcd.drawPixel(x + 2, t, color); lcd.drawPixel(x + 2, b, color); lcd.drawPixel(x, m, color); break;
      case '}': V(x + 1, t + 1, m - 1); V(x + 1, m + 1, b - 1); lcd.drawPixel(x, t, color); lcd.drawPixel(x, b, color); lcd.drawPixel(x + 2, m, color); break;
      case '|': V(x + 1, t, b); break;
      case 0x2016: V(x, t, b); V(x + 2, t, b); break;
      case 0x27E8: for (int i = 0; i <= h; i++) lcd.drawPixel(x + abs(2 * i - h) * 2 / imax(h, 1), t + i, color); break;
      case 0x27E9: for (int i = 0; i <= h; i++) lcd.drawPixel(x + 2 - abs(2 * i - h) * 2 / imax(h, 1), t + i, color); break;
      case '/': lcd.drawLine(x, b, x + 2, t, color); break;
      default: bad++; lcd.drawRect(x, t, 3, h + 1, color);
    }
    return 5;
  }

  // ---------- LaTeX reader ----------
  static bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
  static bool at(const char *s, const char *name) {  // s is at \name, and the name ends there
    size_t n = strlen(name); return *s == '\\' && !strncmp(s + 1, name, n) && !letter(s[1 + n]);
  }
  static bool oneOf(const char *w, const char *list) {   // list: " a b c "
    char k[20]; snprintf(k, sizeof k, " %s ", w); return strstr(list, k) != nullptr;
  }
  static void spaces(const char *&s) { while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++; }
  static void readName(const char *&s, char *out, int size) {   // reads {word}
    int n = 0; spaces(s); if (*s == '{') s++;
    while (*s && *s != '}') { if (n < size - 1) out[n++] = *s; s++; }
    if (*s) s++;
    out[n] = 0;
  }

  Box run(const char *s, int x, int base, int lv, uint8_t color, bool d) {
    depth = 0; bold = words = false; Box all = {0, 0, 0};
    while (*s) {
      Box b = row(s, x + all.w, base, lv, color, d); all = beside(all, b);
      if (*s) { bad++; s += (s[0] == '\\' && s[1]) ? 2 : 1; }          // stray } & or a line break outside a matrix
    }
    if (d && (x < 0 || x + all.w > 193 || base - all.up < 0 || base + all.dn > 62)) bad++;
    return all;
  }

  // Everything up to } & \\ \end \right, or up to `stop`.
  Box row(const char *&s, int x, int base, int lv, uint8_t color, bool d, char stop = 0) {
    Box all = {0, 0, 0}; int last = -1;
    if (++depth > MAX_DEPTH) { bad++; s += strlen(s); depth--; return all; }
    for (;;) {
      if (!words) spaces(s);
      if (!*s || *s == '}' || (stop && *s == stop) || (*s == '&' && !words) || (s[0] == '\\' && s[1] == '\\') || at(s, "end") || at(s, "right")) break;
      const char *look = s; Kind k = ORD; int p = bad;
      scripted(look, 0, 0, lv, color, false, k); bad = p;                 // measure first: the gap depends on the kind
      if (k == BINARY && (last < 0 || last == BINARY || last == REL || last == OPEN || last == PUNCT || last == OP)) k = ORD;   // a minus sign, not a subtraction
      int gap = 0;
      if (!words && last >= 0) {
        if (k == REL || last == REL) gap = (k == last) ? 0 : lv ? 1 : 3;
        else if (k == BINARY || last == BINARY) gap = lv ? 0 : 1;
        else if (last == PUNCT) gap = lv ? 0 : 2;
        else if (k == OP && last != OPEN) gap = lv ? 1 : 3;
        else if (last == OP && k != OPEN && k != CLOSE) gap = lv ? 1 : 3;
      }
      Box b = scripted(s, x + all.w + gap, base, lv, color, d, k);
      b.w += gap; all = beside(all, b); last = (k == BINARY && last < 0) ? ORD : k;
    }
    depth--; return all;
  }

  // {group} or one symbol
  Box arg(const char *&s, int x, int base, int lv, uint8_t color, bool d) {
    if (!words) spaces(s);
    if (!*s || *s == '}' || *s == '&') { bad++; return {0, 0, 0}; }
    if (++depth > MAX_DEPTH) { bad++; s += strlen(s); depth--; return {0, 0, 0}; }
    Kind k; int style = 0; Box b = atom(s, x, base, lv, color, d, k, style); depth--; return b;
  }
  Box measure(const char *s, int lv) { return arg(s, 0, 0, lv, 0, false); }

  // A symbol with its ' ^ and _
  Box scripted(const char *&s, int x, int base, int lv, uint8_t color, bool d, Kind &k) {
    const char *from = s; int style = 0; k = ORD;                     // style: 1 = limits above and below, 2 = integral
    Box n = atom(s, 0, 0, lv, color, false, k, style);
    const char *sup = nullptr, *sub = nullptr; int primes = 0;
    for (;;) {
      if (!words) spaces(s);
      if (at(s, "limits")) { s += 7; style = 1; }
      else if (at(s, "nolimits")) { s += 9; style = 0; }
      else if (*s == '\'' && !words) { s++; primes++; }
      else if (*s == '^' && !sup) { sup = ++s; arg(s, 0, 0, 1, 0, false); }
      else if (*s == '_' && !sub) { sub = ++s; arg(s, 0, 0, 1, 0, false); }
      else break;
    }
    Kind k2; int st2 = 0;
    if (!sup && !sub && !primes) { if (d) atom(from, x, base, lv, color, true, k2, st2); return n; }
    Box u = sup ? measure(sup, 1) : Box{0, 0, 0}, l = sub ? measure(sub, 1) : Box{0, 0, 0};
    if (style == 1) {
      int w = imax(n.w, imax(u.w, l.w)), ub = base - n.up - 2 - u.dn, lb = base + n.dn + 2 + l.up;
      if (d) { atom(from, x + (w - n.w) / 2, base, lv, color, true, k2, st2); if (sup) arg(sup, x + (w - u.w + 1) / 2, ub, 1, color, true); if (sub) arg(sub, x + (w - l.w + 1) / 2, lb, 1, color, true); }
      return {w, sup ? base - ub + u.up : n.up, sub ? lb - base + l.dn : n.dn};
    }
    int cap = lv ? 4 : 6, pw = primes * 2 + (primes ? 1 : 0);
    int ub = base - imax(lv ? 3 : 4, n.up - (style == 2 ? 3 : 2)) - u.dn, lb = base + imax(2, n.dn > 1 ? n.dn : 0);
    if (sub && l.up > 4) lb = imax(lb, base - 2 + l.up);
    if (sup && sub && lb - l.up <= ub + u.dn) lb = ub + u.dn + l.up + 1;
    int sx = x + n.w, bx = style == 2 ? sx - 3 : sx;
    if (d) {
      atom(from, x, base, lv, color, true, k2, st2);
      for (int i = 0; i < primes; i++) lcd.drawFastVLine(sx + 2 * i, base - imax(cap, n.up) - 1, 3, color);
      if (sup) arg(sup, sx + pw, ub, 1, color, true);
      if (sub) arg(sub, bx, lb, 1, color, true);
    }
    int w = imax(n.w + pw + u.w, sub ? bx - x + l.w : 0), up = n.up, dn = n.dn;
    if (primes) up = imax(up, imax(cap, n.up) + 1);
    if (sup) up = imax(up, base - ub + u.up);
    if (sub) dn = imax(dn, lb - base + l.dn);
    return {w, up, dn};
  }

  Box letters(const char *w, int x, int base, int lv, uint8_t color, bool d) {
    Box all = {0, 0, 0}; while (*w) all = beside(all, glyph(next(w), x + all.w, base, lv, color, d)); return all;
  }

  Box atom(const char *&s, int x, int base, int lv, uint8_t color, bool d, Kind &k, int &style) {
    k = ORD;
    if (*s == '{') { s++; Box b = row(s, x, base, lv, color, d); if (*s == '}') s++; else bad++; return b; }
    if (*s == '^' || *s == '_') return {0, 0, 0};                     // script with nothing before it
    if (*s == '\\') return command(s, x, base, lv, color, d, k, style);
    uint16_t c = next(s);
    if (words) return glyph(c, x, base, lv, color, d);
    if (c == '~') return {6, 0, 0};
    if (c == '*') c = 0x2217;
    if (strchr("+-", c) && c < 128) k = BINARY;
    else if (c < 128 && strchr("=<>:", c)) k = REL;
    else if (c < 128 && strchr("([", c)) k = OPEN;
    else if (c < 128 && strchr(")]!", c)) k = CLOSE;
    else if (c < 128 && strchr(",;", c)) k = PUNCT;
    else if (c > 127) {
      if (integralCount(c)) { style = 2; k = OP; return bigIntegral(c, x, base, lv, color, d); }
      if (bigOperator(c)) { style = 1; k = OP; return bigSymbol(c, x, base, lv, color, d); }
      k = kindOf(c);
    }
    return glyph(c, x, base, lv, color, d);
  }

  static int integralCount(uint16_t c) { return c == 0x222B || c == 0x222E ? 1 : c == 0x222C || c == 0x222F ? 2 : c == 0x222D || c == 0x2230 ? 3 : 0; }
  static bool bigOperator(uint16_t c) { return c == 0x2211 || c == 0x220F || c == 0x2210; }
  Box bigIntegral(uint16_t c, int x, int base, int lv, uint8_t color, bool d) {
    int n = integralCount(c), up = lv ? 7 : 10, dn = lv ? 2 : 4, w = 8 + 4 * (n - 1);
    if (d) {
      for (int i = 0; i < n; i++) integralSign(x + 4 * i, base - up, up + dn + 1, color);
      if (c >= 0x222E) lcd.drawRoundRect(x + 1, base - (up - dn) / 2 - 2, w - 3, 5, 2, color);
    }
    return {w, up, dn};
  }
  Box bigSymbol(uint16_t c, int x, int base, int lv, uint8_t color, bool d) {     // sum, product, coproduct, big union ...
    if (lv && c != 0x2210) return glyph(c == 0x2211 ? 0x3A3 : c == 0x220F ? 0x3A0 : c, x, base, 1, color, d);
    int t = base - 8, b = base + 2;
    if (d) {
      if (c == 0x2211) { lcd.drawFastHLine(x, t, 8, color); lcd.drawFastHLine(x, b, 8, color); lcd.drawLine(x, t, x + 4, t + 5, color); lcd.drawLine(x + 4, t + 5, x, b, color); lcd.drawPixel(x + 7, t + 1, color); lcd.drawPixel(x + 7, b - 1, color); }
      else { lcd.drawFastHLine(x, c == 0x220F ? t : b, 9, color); lcd.drawFastVLine(x + 2, t, 11, color); lcd.drawFastVLine(x + 6, t, 11, color); }
    }
    return {10, 8, 2};
  }
  Box bigSet(uint16_t c, int x, int base, uint8_t color, bool d) {                 // big union, intersection, and, or
    int t = base - 8, b = base + 2;
    if (d) switch (c) {
      case 0x222A: lcd.drawFastVLine(x, t, 9, color); lcd.drawFastVLine(x + 8, t, 9, color); lcd.drawFastHLine(x + 2, b, 5, color); lcd.drawPixel(x + 1, b - 1, color); lcd.drawPixel(x + 7, b - 1, color); break;
      case 0x2229: lcd.drawFastVLine(x, t + 2, 9, color); lcd.drawFastVLine(x + 8, t + 2, 9, color); lcd.drawFastHLine(x + 2, t, 5, color); lcd.drawPixel(x + 1, t + 1, color); lcd.drawPixel(x + 7, t + 1, color); break;
      case 0x2228: lcd.drawLine(x, t, x + 4, b, color); lcd.drawLine(x + 8, t, x + 4, b, color); break;
      case 0x2227: lcd.drawLine(x, b, x + 4, t, color); lcd.drawLine(x + 8, b, x + 4, t, color); break;
      default:
        lcd.drawRoundRect(x, t + 1, 9, 9, 3, color);
        if (c == 0x2295) { lcd.drawFastVLine(x + 4, t + 1, 9, color); lcd.drawFastHLine(x, t + 5, 9, color); }
        else { lcd.drawLine(x + 2, t + 3, x + 6, t + 7, color); lcd.drawLine(x + 6, t + 3, x + 2, t + 7, color); }
    }
    return {10, 8, 2};
  }

  uint16_t bracket(const char *&s) {                 // the symbol after \left or \right
    spaces(s);
    if (*s != '\\') return next(s);
    s++; char w[10]; int n = 0;
    if (letter(*s)) while (letter(*s)) { if (n < 9) w[n++] = *s; s++; } else if (*s) w[n++] = *s++;
    w[n] = 0;
    if (!strcmp(w, "{") || !strcmp(w, "lbrace")) return '{';
    if (!strcmp(w, "}") || !strcmp(w, "rbrace")) return '}';
    if (!strcmp(w, "|") || !strcmp(w, "Vert") || !strcmp(w, "lVert") || !strcmp(w, "rVert")) return 0x2016;
    if (!strcmp(w, "vert") || !strcmp(w, "lvert") || !strcmp(w, "rvert")) return '|';
    if (!strcmp(w, "langle")) return 0x27E8;
    if (!strcmp(w, "rangle")) return 0x27E9;
    if (!strcmp(w, "lfloor")) return 0x230A;
    if (!strcmp(w, "rfloor")) return 0x230B;
    if (!strcmp(w, "lceil")) return 0x2308;
    if (!strcmp(w, "rceil")) return 0x2309;
    return 0xFFFD;
  }

  Box fraction(const char *&s, int x, int base, int lv, int inner, bool bar, uint8_t color, bool d) {
    const char *top = s; Box a = arg(s, 0, 0, inner, 0, false); const char *bottom = s; Box b = arg(s, 0, 0, inner, 0, false);
    int axis = base - (lv ? 2 : 3), w = imax(a.w, b.w) + 1, ta = axis - 2 - a.dn, tb = axis + 2 + b.up;
    if (d) { arg(top, x + 1 + (w - a.w + 1) / 2, ta, inner, color, true); arg(bottom, x + 1 + (w - b.w + 1) / 2, tb, inner, color, true); if (bar) lcd.drawFastHLine(x + 1, axis, w, color); }
    return {w + 3, base - ta + a.up, tb - base + b.dn};
  }

  // \begin{...} ... \end{...}
  Box matrix(const char *&s, int x, int base, int lv, uint8_t color, bool d) {
    char name[14], cols[16] = ""; readName(s, name, sizeof name);
    int len = strlen(name); if (len && name[len - 1] == '*') name[len - 1] = 0;
    if (!strcmp(name, "array")) readName(s, cols, sizeof cols);
    bool cases = !strcmp(name, "cases"), lines = oneOf(name, " aligned align split gathered equation gather "); uint16_t L = 0, R = 0;
    if (!strcmp(name, "pmatrix")) L = '(', R = ')';
    else if (!strcmp(name, "bmatrix")) L = '[', R = ']';
    else if (!strcmp(name, "Bmatrix")) L = '{', R = '}';
    else if (!strcmp(name, "vmatrix")) L = R = '|';
    else if (!strcmp(name, "Vmatrix")) L = R = 0x2016;
    else if (cases) L = '{';
    else if (!lines && !oneOf(name, " matrix smallmatrix array ")) bad++;
    if (!strcmp(name, "smallmatrix")) lv = 1;
    char align[MAX_COLS]; bool rule[MAX_COLS + 1] = {false}; int n = 0;
    for (int i = 0; i < MAX_COLS; i++) align[i] = cases ? 'l' : !strcmp(name, "gathered") ? 'c' : lines ? (i % 2 ? 'l' : 'r') : 'c';
    for (char *p = cols; *p; p++) if (*p == '|') rule[n] = true; else if (n < MAX_COLS && strchr("lcr", *p)) align[n++] = *p;
    int8_t up[MAX_ROWS], dn[MAX_ROWS]; int16_t cw[MAX_COLS] = {0}; int rows = 0, used = 0; const char *body = s;
    for (int pass = 0; pass < (d ? 2 : 1); pass++) {
      static const int GAP = 2; int h = 0, w = 0, top = 0, cx[MAX_COLS + 1];
      if (pass) {
        for (int i = 0; i < rows; i++) h += up[i] + dn[i] + 1 + (i ? GAP : 0);
        top = base - (lv ? 2 : 3) - h / 2; cx[0] = x + (L ? 6 : 1);
        for (int i = 0; i < used; i++) cx[i + 1] = cx[i] + cw[i] + (lines && i % 2 == 0 ? 2 : 6);
        (void)w; s = body;
      }
      int r = 0, c = 0, y = top, bu = lv ? 4 : 6, bd = 0;
      for (;;) {
        const char *cell = s; Box b = row(s, 0, 0, lv, 0, false);
        if (c < MAX_COLS && r < MAX_ROWS) {
          if (!pass) { cw[c] = imax(cw[c], b.w); used = imax(used, c + 1); bu = imax(bu, b.up); bd = imax(bd, b.dn); }
          else { int shift = align[c] == 'l' ? 0 : align[c] == 'r' ? cw[c] - b.w : (cw[c] - b.w) / 2; row(cell, cx[c] + shift, y + up[r], lv, color, true); }
        } else bad++;
        if (*s == '&') { s++; c++; continue; }
        bool more = s[0] == '\\' && s[1] == '\\'; const char *peek = s;
        if (more) { peek += 2; spaces(peek); if (at(peek, "end")) { s = peek; more = false; } }
        if (r < MAX_ROWS) { if (!pass) { up[r] = bu; dn[r] = bd; rows = r + 1; } else y += up[r] + dn[r] + 1 + GAP; }
        if (!more) break;
        s += 2; r++; c = 0; bu = lv ? 4 : 6; bd = 0;
      }
      if (at(s, "end")) { s += 4; char skip[14]; readName(s, skip, sizeof skip); } else { if (*s) s++; bad++; }
      if (pass) {
        int right = cx[used] - (used && lines && (used - 1) % 2 == 0 ? 2 : 6);
        if (L) fence(L, x, top - 1, top + h, color, true);
        if (R) fence(R, right, top - 1, top + h, color, true);
        for (int i = 0; i <= used; i++) if (rule[i]) lcd.drawFastVLine(i == used ? right + 1 : cx[i] - 3, top - 1, h + 2, color);
      }
    }
    int h = 0, w = (L ? 6 : 1) + (R ? 5 : 1); for (int i = 0; i < rows; i++) h += up[i] + dn[i] + 1 + (i ? 2 : 0);
    for (int i = 0; i < used; i++) w += cw[i] + (i + 1 < used ? (lines && i % 2 == 0 ? 2 : 6) : 0);
    int t = (lv ? 2 : 3) + h / 2; return {w + 1, t + 1, h - t};
  }

  Box command(const char *&s, int x, int base, int lv, uint8_t color, bool d, Kind &k, int &style) {
    s++; char w[20]; int n = 0;
    if (letter(*s)) while (letter(*s)) { if (n < 19) w[n++] = *s; s++; } else if (*s) w[n++] = *s++;
    w[n] = 0; if (*s == '*' && !strcmp(w, "operatorname")) s++;
    const Box none = {0, 0, 0};

    if (n == 1 && !letter(w[0])) switch (w[0]) {     // \, \; \{ and friends
      case ',': return {3, 0, 0};
      case ':': return {4, 0, 0};
      case ';': return {5, 0, 0};
      case ' ': return {6, 0, 0};
      case '!': return {-2, 0, 0};
      case '{': k = OPEN; return glyph('{', x, base, lv, color, d);
      case '}': k = CLOSE; return glyph('}', x, base, lv, color, d);
      case '|': return glyph(0x2016, x, base, lv, color, d);
      default: return glyph((uint8_t)w[0], x, base, lv, color, d);
    }
    if (oneOf(w, " tag label color textcolor ")) {   // not shown
      char skip[24]; readName(s, skip, sizeof skip); return none;
    }
    if (oneOf(w, " nonumber notag hline rm bf it mathstrut phantom left. null ")) return none;
    if (!strcmp(w, "substack")) { spaces(s); return arg(s, x, base, lv, color, d); }
    if (!strcmp(w, "quad")) return {12, 0, 0};
    if (!strcmp(w, "qquad")) return {24, 0, 0};
    if (oneOf(w, " displaystyle textstyle scriptstyle big Big bigg Bigg bigl bigr Bigl Bigr biggl biggr middle limits nolimits ")) return none;
    if (!strcmp(w, "frac") || !strcmp(w, "dfrac") || !strcmp(w, "cfrac")) return fraction(s, x, base, lv, lv, true, color, d);
    if (!strcmp(w, "tfrac")) return fraction(s, x, base, lv, 1, true, color, d);
    if (oneOf(w, " binom dbinom tbinom ")) {
      const char *from = s; Box b = fraction(s, 0, 0, lv, lv, false, 0, false);
      if (d) { fence('(', x, base - b.up, base + b.dn, color, true); fraction(from, x + 4, base, lv, lv, false, color, true); fence(')', x + 2 + b.w, base - b.up, base + b.dn, color, true); }
      return {b.w + 8, b.up, b.dn};
    }
    if (!strcmp(w, "begin")) return matrix(s, x, base, lv, color, d);
    if (!strcmp(w, "left")) {
      uint16_t L = bracket(s); const char *in = s; Box b = row(s, 0, 0, lv, 0, false);
      int axis = lv ? 2 : 3, reach = imax(lv ? 3 : 4, imax(b.up - axis, b.dn + axis)) + (b.up > 8 ? 1 : 0), a = fence(L, 0, 0, 0, 0, false);
      if (at(s, "right")) s += 6; else bad++;
      uint16_t R = bracket(s);
      if (d) { fence(L, x, base - axis - reach, base - axis + reach, color, true); row(in, x + a, base, lv, color, true); fence(R, x + a + b.w - 1, base - axis - reach, base - axis + reach, color, true); }
      return {a + b.w + fence(R, 0, 0, 0, 0, false), axis + reach, reach - axis};
    }
    if (!strcmp(w, "sqrt")) {
      const char *deg = nullptr; Box g = none; spaces(s);
      if (*s == '[') { deg = ++s; g = row(s, 0, 0, 1, 0, false, ']'); if (*s) s++; }
      const char *in = s; Box b = arg(s, 0, 0, lv, 0, false); b.up = imax(b.up, lv ? 4 : 6);
      int hook = 5, gx = deg ? imax(1, g.w - 3) : lv ? 0 : 1, t = base - b.up - 2, gb = imin(base - 4, t + 4) - g.dn;
      if (d) {
        lcd.drawLine(x + gx, base + b.dn - 2, x + gx + 1, base + b.dn - 2, color); lcd.drawLine(x + gx + 2, base + b.dn, x + gx + hook - 1, t + 1, color); lcd.drawPixel(x + gx + 1, base + b.dn - 1, color);
        lcd.drawFastHLine(x + gx + hook - 1, t, b.w + 2, color); arg(in, x + gx + hook + 1, base, lv, color, true); if (deg) row(deg, x, gb, 1, color, true, ']');
      }
      return {gx + hook + b.w + 2, imax(b.up + 2, deg ? base - gb + g.up : 0), b.dn};
    }
    if (oneOf(w, " vec hat widehat bar overline tilde widetilde dot ddot dddot check overrightarrow underline underbrace overbrace ")) {
      const char *in = s; Box b = arg(s, 0, 0, lv, 0, false); if (d) arg(in, x, base, lv, color, true);
      int c = x + imax(b.w - 2, 0) / 2, t = base - b.up, e = x + imax(b.w - 2, 0); bool wide = b.w > 7; auto P = [&](int px, int py) { if (d) lcd.drawPixel(px, py, color); };
      if (!strcmp(w, "underline")) { if (d) lcd.drawFastHLine(x, base + b.dn + 2, b.w - 1, color); return {b.w, b.up, b.dn + 2}; }
      if (strstr(w, "brace")) {
        bool under = w[0] == 'u'; int y = under ? base + b.dn + 2 : t - 2, q = under ? 1 : -1;
        if (d) { lcd.drawFastHLine(x + 1, y, imax(b.w - 3, 1), color); P(x, y - q); P(e, y - q); P(c, y + q); }
        style = 1; return {b.w, under ? b.up : b.up + 3, under ? b.dn + 3 : b.dn};
      }
      if (!strcmp(w, "dot")) { P(c, t - 2); return {b.w, b.up + 2, b.dn}; }
      if (!strcmp(w, "ddot")) { P(c - 1, t - 2); P(c + 1, t - 2); return {b.w, b.up + 2, b.dn}; }
      if (!strcmp(w, "dddot")) { P(c - 2, t - 2); P(c, t - 2); P(c + 2, t - 2); return {b.w, b.up + 2, b.dn}; }
      if (!strcmp(w, "bar") || !strcmp(w, "overline")) { if (d) lcd.drawFastHLine(x, t - 2, b.w - 1, color); return {b.w, b.up + 2, b.dn}; }
      if (!strcmp(w, "vec") || !strcmp(w, "overrightarrow")) { if (d) lcd.drawFastHLine(x, t - 3, b.w - 1, color); P(e - 1, t - 4); P(e - 1, t - 2); return {b.w, b.up + 4, b.dn}; }
      if (strstr(w, "tilde")) { for (int i = x; i <= e; i++) P(i, t - ((i - x) * 4 / imax(e - x + 1, 1) % 4 == 0 || (i - x) * 4 / imax(e - x + 1, 1) == 2 ? 2 : 3)); return {b.w, b.up + 3, b.dn}; }
      if (wide && strstr(w, "hat")) { if (d) { lcd.drawLine(x, t - 2, c, t - 4, color); lcd.drawLine(c, t - 4, e, t - 2, color); } return {b.w, b.up + 4, b.dn}; }
      int q = w[0] == 'c' ? 1 : 0; P(c, t - 3 + q); P(c - 1, t - 2 - q); P(c + 1, t - 2 - q); return {b.w, b.up + 3, b.dn};
    }
    if (oneOf(w, " text mathrm textrm mathit textit mathsf operatorname mathbf textbf boldsymbol bm ")) {
      bool b0 = bold, w0 = words; if (strstr(w, "b")) bold = true;
      if (oneOf(w, " text textrm textit textbf operatorname ")) words = true;
      if (!strcmp(w, "operatorname")) k = OP;
      spaces(s); Box b = arg(s, x, base, lv, color, d); bold = b0; words = w0; return b;
    }
    if (!strcmp(w, "mathbb") || !strcmp(w, "mathcal") || !strcmp(w, "mathscr") || !strcmp(w, "mathfrak")) {
      static const uint16_t BB[][2] = {{'R', 0x211D}, {'C', 0x2102}, {'Z', 0x2124}, {'N', 0x2115}, {'Q', 0x211A}, {'P', 0x2119}, {'H', 0x210D}},
        CAL[][2] = {{'L', 0x2112}, {'F', 0x2131}, {'H', 0x210B}, {'B', 0x212C}, {'E', 0x2130}, {'M', 0x2133}, {'R', 0x211B}, {'I', 0x2110}};
      char a[4]; readName(s, a, sizeof a); uint16_t c = a[0]; bool b0 = bold;
      if (w[4] == 'b') { for (auto &p : BB) if (p[0] == c) c = p[1]; if (c < 128) bold = true; }
      else for (auto &p : CAL) if (p[0] == c) c = p[1];
      Box b = glyph(c, x, base, lv, color, d); bold = b0; return b;
    }
    if (!strcmp(w, "boxed")) {
      const char *in = s; Box b = arg(s, 0, 0, lv, 0, false);
      if (d) { arg(in, x + 3, base, lv, color, true); lcd.drawRect(x, base - b.up - 3, b.w + 5, b.up + b.dn + 7, color); }
      return {b.w + 6, b.up + 3, b.dn + 3};
    }
    if (!strcmp(w, "cancel") || !strcmp(w, "not")) {
      const char *in = s; Box b = arg(s, 0, 0, lv, 0, false); if (w[0] == 'n') k = REL;
      if (d) { arg(in, x, base, lv, color, true); if (w[0] == 'n') lcd.drawLine(x + 1, base, x + 3, base - 6, color); else lcd.drawLine(x, base + b.dn + 1, x + b.w - 2, base - b.up - 1, color); }
      return {b.w, b.up + 1, b.dn + 1};
    }
    if (oneOf(w, " overset stackrel underset ")) {   // {small}{normal}
      const char *a0 = s; Box a = arg(s, 0, 0, 1, 0, false); const char *b0 = s; Box b = arg(s, 0, 0, lv, 0, false); k = REL;
      int ww = imax(a.w, b.w), y = w[0] == 'u' ? base + b.dn + 2 + a.up : base - b.up - 2 - a.dn;
      if (d) { arg(b0, x + (ww - b.w) / 2, base, lv, color, true); arg(a0, x + (ww - a.w + 1) / 2, y, 1, color, true); }
      return {ww, imax(b.up, base - y + a.up), imax(b.dn, y - base + a.dn)};
    }
    if (!strcmp(w, "xrightarrow") || !strcmp(w, "xleftarrow")) {
      const char *in = s; Box b = arg(s, 0, 0, 1, 0, false); int ww = imax(b.w + 5, 12), y = base - 3; k = REL;
      if (d) { arrow(w[1] == 'r' ? x : x + ww - 2, y, w[1] == 'r' ? x + ww - 2 : x, y, color); arg(in, x + (ww - b.w) / 2, y - 3 - b.dn, 1, color, true); }
      return {ww, 6 + b.dn + b.up, 0};
    }
    if (!strcmp(w, "pmod")) {
      const char *in = s; Box b = arg(s, 0, 0, lv, 0, false), a = letters(" (mod ", x, base, lv, color, d);
      if (d) { arg(in, x + a.w, base, lv, color, true); glyph(')', x + a.w + b.w, base, lv, color, true); }
      return {a.w + b.w + (lv ? 4 : 6), imax(a.up, b.up), b.dn};
    }
    if (!strcmp(w, "ce")) {                          // chemistry: \ce{H2O}, digits after a letter drop
      Box all = none; spaces(s); if (*s == '{') s++; bool drop = false;
      while (*s && *s != '}') { uint16_t c = next(s); if (c == '-' && *s == '>') { s++; c = 0x2192; } bool low = drop && c >= '0' && c <= '9'; Box g = glyph(c, x + all.w, low ? base + 2 : base, low ? 1 : lv, color, d); if (low) g.dn += 2; all = beside(all, g); if (!low) drop = (c < 128 && letter(c)) || c == ')'; }
      if (*s) s++;
      return all;
    }
    if (oneOf(w, " bigcup bigcap bigvee bigwedge bigoplus bigotimes ")) {
      uint16_t c = !strcmp(w, "bigcup") ? 0x222A : !strcmp(w, "bigcap") ? 0x2229 : !strcmp(w, "bigvee") ? 0x2228 : !strcmp(w, "bigwedge") ? 0x2227 : !strcmp(w, "bigoplus") ? 0x2295 : 0x2297;
      style = 1; k = OP; return lv ? glyph(c, x, base, lv, color, d) : bigSet(c, x, base, color, d);
    }
    if (oneOf(w, " lim max min sup inf argmax argmin limsup liminf ")) { style = 1; k = OP; return letters(w, x, base, lv, color, d); }
    if (oneOf(w, " sin cos tan cot sec csc arcsin arccos arctan sinh cosh tanh coth sech csch ln log lg exp det dim ker rank tr deg gcd lcm arg mod Pr Re Im sgn erf erfc div grad curl Var Cov adj span proj Res sinc rect diag cis ")) {
      k = OP; return letters(w, x, base, lv, color, d);
    }
    if (!strcmp(w, "bmod")) { k = BINARY; return letters(" mod ", x, base, lv, color, d); }
    if (!strcmp(w, "implies") || !strcmp(w, "iff")) { k = REL; return glyph(w[1] == 'm' ? 0x21D2 : 0x21D4, x, base, lv, color, d); }
    if (!strcmp(w, "dots") || !strcmp(w, "ldots") || !strcmp(w, "dotsc")) { if (d) for (int i = 0; i < 3; i++) lcd.drawPixel(x + 1 + 3 * i, base, color); return {10, 0, 0}; }
    if (!strcmp(w, "cdots") || !strcmp(w, "dotsb")) { if (d) for (int i = 0; i < 3; i++) lcd.drawPixel(x + 1 + 3 * i, base - (lv ? 2 : 3), color); return {10, 3, 0}; }
    const Command *table; int count = commands(table);
    for (int i = 0; i < count; i++) if (!strcmp(table[i].name, w)) {
      uint16_t c = table[i].code; k = (Kind)table[i].kind;
      if (integralCount(c)) { style = 2; return bigIntegral(c, x, base, lv, color, d); }
      if (bigOperator(c)) { style = 1; return bigSymbol(c, x, base, lv, color, d); }
      return glyph(c, x, base, lv, color, d);
    }
    bad++; snprintf(unknown, sizeof unknown, "\\%s", w); if (d) lcd.drawRect(x, base - 6, 5, 7, color);
    return {6, 6, 0};
  }
  static int imin(int a, int b) { return a < b ? a : b; }

  static Kind kindOf(uint16_t c) {
    const Command *t; int n = commands(t);
    for (int i = 0; i < n; i++) if (t[i].code == c) return (Kind)t[i].kind;
    return ORD;
  }
  static int commands(const Command *&t) {
    static const Command T[] = {
      {"alpha", 0x03B1, ORD}, {"beta", 0x03B2, ORD}, {"gamma", 0x03B3, ORD}, {"delta", 0x03B4, ORD}, {"epsilon", 0x03F5, ORD},
      {"varepsilon", 0x03B5, ORD}, {"zeta", 0x03B6, ORD}, {"eta", 0x03B7, ORD}, {"theta", 0x03B8, ORD}, {"vartheta", 0x03D1, ORD},
      {"iota", 0x03B9, ORD}, {"kappa", 0x03BA, ORD}, {"lambda", 0x03BB, ORD}, {"mu", 0x03BC, ORD}, {"nu", 0x03BD, ORD},
      {"xi", 0x03BE, ORD}, {"omicron", 0x03BF, ORD}, {"pi", 0x03C0, ORD}, {"varpi", 0x03D6, ORD}, {"rho", 0x03C1, ORD},
      {"varrho", 0x03F1, ORD}, {"sigma", 0x03C3, ORD}, {"varsigma", 0x03C2, ORD}, {"tau", 0x03C4, ORD}, {"upsilon", 0x03C5, ORD},
      {"phi", 0x03D5, ORD}, {"varphi", 0x03C6, ORD}, {"chi", 0x03C7, ORD}, {"psi", 0x03C8, ORD}, {"omega", 0x03C9, ORD},
      {"Gamma", 0x0393, ORD}, {"Delta", 0x0394, ORD}, {"Theta", 0x0398, ORD}, {"Lambda", 0x039B, ORD}, {"Xi", 0x039E, ORD},
      {"Pi", 0x03A0, ORD}, {"Sigma", 0x03A3, ORD}, {"Upsilon", 0x03A5, ORD}, {"Phi", 0x03A6, ORD}, {"Psi", 0x03A8, ORD},
      {"Omega", 0x03A9, ORD}, {"infty", 0x221E, ORD}, {"partial", 0x2202, ORD}, {"nabla", 0x2207, ORD}, {"forall", 0x2200, ORD},
      {"exists", 0x2203, ORD}, {"nexists", 0x2204, ORD}, {"emptyset", 0x2205, ORD}, {"varnothing", 0x2205, ORD}, {"hbar", 0x210F, ORD},
      {"hslash", 0x210F, ORD}, {"ell", 0x2113, ORD}, {"wp", 0x2118, ORD}, {"aleph", 0x2135, ORD}, {"imath", 0x0131, ORD},
      {"jmath", 0x0237, ORD}, {"angle", 0x2220, ORD}, {"measuredangle", 0x2221, ORD}, {"sphericalangle", 0x2222, ORD}, {"degree", 0x00B0, ORD},
      {"prime", 0x2032, ORD}, {"dprime", 0x2033, ORD}, {"circledR", 0x00AE, ORD}, {"copyright", 0x00A9, ORD}, {"pounds", 0x00A3, ORD},
      {"dagger", 0x2020, ORD}, {"ddagger", 0x2021, ORD}, {"S", 0x00A7, ORD}, {"P", 0x00B6, ORD}, {"neg", 0x00AC, ORD},
      {"lnot", 0x00AC, ORD}, {"top", 0x22A4, ORD}, {"bot", 0x22A5, ORD}, {"therefore", 0x2234, ORD}, {"because", 0x2235, ORD},
      {"triangle", 0x25B3, ORD}, {"square", 0x25A1, ORD}, {"Box", 0x25A1, ORD}, {"blacksquare", 0x25A0, ORD}, {"qed", 0x220E, ORD},
      {"Diamond", 0x25C7, ORD}, {"lozenge", 0x25CA, ORD}, {"bigstar", 0x2605, ORD}, {"star", 0x22C6, ORD}, {"checkmark", 0x2713, ORD},
      {"diameter", 0x2300, ORD}, {"ohm", 0x03A9, ORD}, {"mho", 0x2127, ORD}, {"angstrom", 0x00C5, ORD}, {"ground", 0x23DA, ORD},
      {"micro", 0x00B5, ORD}, {"vdots", 0x22EE, ORD}, {"ddots", 0x22F1, ORD}, {"surd", 0x221A, ORD}, 
      {"bigcirc", 0x25CB, ORD}, {"permil", 0x2030, ORD}, {"Laplace", 0x2112, ORD},
      {"Fourier", 0x2131, ORD}, {"varpropto", 0x221D, ORD}, {"R", 0x211D, ORD}, {"C", 0x2102, ORD}, {"Z", 0x2124, ORD},
      {"N", 0x2115, ORD}, {"Q", 0x211A, ORD}, {"backslash", 0x005C, ORD}, {"colon", 0x003A, ORD}, {"complement", 0x2201, ORD},
      {"blacktriangle", 0x25B2, ORD}, {"triangledown", 0x25BD, ORD}, {"blacktriangledown", 0x25BC, ORD}, {"bullet", 0x2022, ORD}, {"clubsuit", 0x2663, ORD},
      {"heartsuit", 0x2665, ORD}, {"spadesuit", 0x2660, ORD}, {"diamondsuit", 0x2666, ORD}, {"vert", 0x007C, ORD}, {"lvert", 0x007C, ORD},
      {"rvert", 0x007C, ORD}, {"Vert", 0x2016, ORD}, {"lVert", 0x2016, ORD}, {"rVert", 0x2016, ORD}, {"times", 0x00D7, BINARY},
      {"div", 0x00F7, BINARY}, {"cdot", 0x00B7, BINARY}, {"ast", 0x2217, BINARY}, {"circ", 0x2218, BINARY}, {"pm", 0x00B1, BINARY},
      {"mp", 0x2213, BINARY}, {"oplus", 0x2295, BINARY}, {"ominus", 0x2296, BINARY}, {"otimes", 0x2297, BINARY}, {"odot", 0x2299, BINARY},
      {"oslash", 0x2298, BINARY}, {"cup", 0x222A, BINARY}, {"cap", 0x2229, BINARY}, {"setminus", 0x2216, BINARY}, {"wedge", 0x2227, BINARY},
      {"land", 0x2227, BINARY}, {"vee", 0x2228, BINARY}, {"lor", 0x2228, BINARY}, {"veebar", 0x22BB, BINARY}, {"xor", 0x22BB, BINARY},
      {"uplus", 0x228E, BINARY}, {"sqcup", 0x2294, BINARY}, {"sqcap", 0x2293, BINARY}, {"ltimes", 0x22C9, BINARY}, {"rtimes", 0x22CA, BINARY},
      {"bowtie", 0x22C8, BINARY}, {"wr", 0x2240, BINARY}, {"barwedge", 0x22BC, BINARY}, {"nand", 0x22BC, BINARY}, {"nor", 0x22BD, BINARY},
      {"triangleleft", 0x25C1, BINARY}, {"triangleright", 0x25B7, BINARY}, {"diamond", 0x22C4, BINARY}, {"boxplus", 0x229E, BINARY}, {"boxtimes", 0x22A0, BINARY},
      {"dotplus", 0x2214, BINARY}, {"convolution", 0x2217, BINARY}, {"leq", 0x2264, REL}, {"le", 0x2264, REL}, {"geq", 0x2265, REL},
      {"ge", 0x2265, REL}, {"neq", 0x2260, REL}, {"ne", 0x2260, REL}, {"approx", 0x2248, REL}, {"equiv", 0x2261, REL},
      {"sim", 0x223C, REL}, {"simeq", 0x2243, REL}, {"cong", 0x2245, REL}, {"propto", 0x221D, REL}, {"ll", 0x226A, REL},
      {"gg", 0x226B, REL}, {"lll", 0x22D8, REL}, {"ggg", 0x22D9, REL}, {"lesssim", 0x2272, REL}, {"gtrsim", 0x2273, REL},
      {"leqslant", 0x2264, REL}, {"geqslant", 0x2265, REL}, {"prec", 0x227A, REL}, {"succ", 0x227B, REL}, {"preceq", 0x227C, REL},
      {"succeq", 0x227D, REL}, {"doteq", 0x2250, REL}, {"triangleq", 0x225C, REL}, {"coloneqq", 0x2254, REL}, {"in", 0x2208, REL},
      {"notin", 0x2209, REL}, {"ni", 0x220B, REL}, {"subset", 0x2282, REL}, {"supset", 0x2283, REL}, {"subseteq", 0x2286, REL},
      {"supseteq", 0x2287, REL}, {"subsetneq", 0x228A, REL}, {"supsetneq", 0x228B, REL}, {"nsubseteq", 0x2288, REL}, {"sqsubseteq", 0x2291, REL},
      {"sqsupseteq", 0x2292, REL}, {"parallel", 0x2225, REL}, {"nparallel", 0x2226, REL}, {"perp", 0x22A5, REL}, {"mid", 0x2223, REL},
      {"nmid", 0x2224, REL}, {"vdash", 0x22A2, REL}, {"dashv", 0x22A3, REL}, {"models", 0x22A8, REL}, {"vDash", 0x22A8, REL},
      {"asymp", 0x224D, REL}, {"approxeq", 0x224A, REL}, {"nless", 0x226E, REL}, {"ngtr", 0x226F, REL}, {"nleq", 0x2270, REL},
      {"ngeq", 0x2271, REL}, {"nsim", 0x2241, REL}, {"ncong", 0x2247, REL}, {"nequiv", 0x2262, REL}, {"napprox", 0x2249, REL},
      {"wedgeq", 0x2259, REL}, {"defeq", 0x225D, REL}, {"questeq", 0x225F, REL}, {"to", 0x2192, REL}, {"rightarrow", 0x2192, REL},
      {"leftarrow", 0x2190, REL}, {"gets", 0x2190, REL}, {"uparrow", 0x2191, REL}, {"downarrow", 0x2193, REL}, {"leftrightarrow", 0x2194, REL},
      {"updownarrow", 0x2195, REL}, {"Rightarrow", 0x21D2, REL}, {"Leftarrow", 0x21D0, REL}, {"Leftrightarrow", 0x21D4, REL}, {"Uparrow", 0x21D1, REL},
      {"Downarrow", 0x21D3, REL}, {"Updownarrow", 0x21D5, REL}, {"longrightarrow", 0x2192, REL}, {"longleftarrow", 0x2190, REL}, {"Longrightarrow", 0x21D2, REL},
      {"longleftrightarrow", 0x2194, REL}, {"Longleftrightarrow", 0x21D4, REL}, {"mapsto", 0x21A6, REL}, {"longmapsto", 0x21A6, REL}, {"hookrightarrow", 0x21AA, REL},
      {"hookleftarrow", 0x21A9, REL}, {"nearrow", 0x2197, REL}, {"searrow", 0x2198, REL}, {"swarrow", 0x2199, REL}, {"nwarrow", 0x2196, REL},
      {"rightleftharpoons", 0x21CC, REL}, {"leftrightharpoons", 0x21CB, REL}, {"rightharpoonup", 0x21C0, REL}, {"rightharpoondown", 0x21C1, REL}, {"leftharpoonup", 0x21BC, REL},
      {"leftharpoondown", 0x21BD, REL}, {"leftrightarrows", 0x21C6, REL}, {"rightleftarrows", 0x21C4, REL}, {"rightrightarrows", 0x21C9, REL}, {"circlearrowleft", 0x21BA, REL},
      {"circlearrowright", 0x21BB, REL}, {"curvearrowleft", 0x21B6, REL}, {"curvearrowright", 0x21B7, REL}, {"rightsquigarrow", 0x21DD, REL}, {"leadsto", 0x21DD, REL},
      {"nrightarrow", 0x219B, REL}, {"nleftarrow", 0x219A, REL}, {"nRightarrow", 0x21CF, REL}, {"twoheadrightarrow", 0x21A0, REL}, {"langle", 0x27E8, OPEN},
      {"lfloor", 0x230A, OPEN}, {"lceil", 0x2308, OPEN}, {"lbrace", 0x007B, OPEN}, {"lbrack", 0x005B, OPEN}, {"rangle", 0x27E9, CLOSE},
      {"rfloor", 0x230B, CLOSE}, {"rceil", 0x2309, CLOSE}, {"rbrace", 0x007D, CLOSE}, {"rbrack", 0x005D, CLOSE}, {"int", 0x222B, OP},
      {"iint", 0x222C, OP}, {"iiint", 0x222D, OP}, {"oint", 0x222E, OP}, {"oiint", 0x222F, OP}, {"oiiint", 0x2230, OP},
      {"sum", 0x2211, OP}, {"prod", 0x220F, OP}, {"coprod", 0x2210, OP}
    };
    t = T; return sizeof T / sizeof T[0];
  }
};
