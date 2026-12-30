// Expr - works out typed maths. MIT licence.
//   double y; const char *error = Expr::eval("2sin(x)+1", 0.5, 0, false, y);     nullptr = fine
// Knows + - * / ^ ! ( ) numbers like 2.5E3, x, Ans, pi, e, sqrt sin cos tan asin acos atan ln log abs.
// Like a Casio, 1/2x means 1/(2x): a hidden multiplication goes before / and *. A missing ) at the end is fine.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

class Expr {
 public:
  static const char *eval(const char *s, double x, double ans, bool degrees, double &out) {
    Expr p; p.s = s; p.x = x; p.ans = ans; p.deg = degrees; out = NAN;
    if (!*s) return "Nothing to work out";
    double v = p.sum(); if (!p.error && *p.s) p.error = "Check the typing";
    if (!p.error && isinf(v)) p.error = "Too big";
    if (!p.error && isnan(v)) p.error = "Not a real number";
    if (!p.error) out = v;
    return p.error;
  }
  // 10 digits, as m.text() likes it: 1.5×10^{-7}
  static void format(char *out, size_t size, double v, int digits = 10) {
    char b[40]; snprintf(b, sizeof b, "%.*g", digits, v == 0 ? 0.0 : v); char *e = strchr(b, 'e');
    if (!e) { snprintf(out, size, "%s", b); return; }
    *e = 0; snprintf(out, size, "%s×10^{%d}", b, atoi(e + 1));
  }
  static bool fraction(double v, long &n, long &d) {             // true if v is a simple fraction
    double a = fabs(v), f = a; long p0 = 0, q0 = 1, p1 = 1, q1 = 0;
    if (a > 1e6) return false;
    for (int i = 0; i < 20; i++) {
      long k = (long)floor(f), p2 = k * p1 + p0, q2 = k * q1 + q0; if (q2 > 9999) return false;
      p0 = p1; q0 = q1; p1 = p2; q1 = q2;
      if (fabs(a - (double)p1 / q1) < 1e-11 * (a > 1 ? a : 1)) { n = v < 0 ? -p1 : p1; d = q1; return true; }
      if (f - k < 1e-12) return false;
      f = 1 / (f - k);
    }
    return false;
  }

 private:
  const char *s = "", *error = nullptr; double x = 0, ans = 0; bool deg = false; int depth = 0;
  double fail(const char *e) { if (!error) error = e; return NAN; }
  void skip() { while (*s == ' ') s++; }
  bool starts() { skip(); return (*s >= '0' && *s <= '9') || *s == '.' || *s == '(' || (*s >= 'a' && *s <= 'z') || *s == 'A'; }
  double sum() {
    if (++depth > 24) { depth--; return fail("Too many brackets"); }
    double v = term();
    for (skip(); !error && (*s == '+' || *s == '-'); skip()) { char c = *s++; double b = term(); v = c == '+' ? v + b : v - b; }
    depth--; return v;
  }
  double term() {
    double v = joined();
    for (skip(); !error && (*s == '*' || *s == '/'); skip()) { char c = *s++; double b = joined(); if (c == '/' && b == 0) return fail("Cannot divide by 0"); v = c == '*' ? v * b : v / b; }
    return v;
  }
  double joined() {                                               // 2x, 3(4), 2sin(x)
    skip(); if (*s == '-' || *s == '+') { char c = *s++; if (++depth > 24) { depth--; return fail("Too many signs"); } double v = joined(); depth--; return c == '-' ? -v : v; }
    double v = power(); while (!error && starts()) v *= power(); return v;
  }
  double power() {
    double v = atom(); skip();
    while (!error && *s == '!') { s++; skip(); if (v < 0 || v > 170 || v != floor(v)) return fail("! needs 0 to 170"); double f = 1; for (int i = 2; i <= v; i++) f *= i; v = f; }
    if (!error && *s == '^') {
      s++; skip(); bool minus = false; while (*s == '-' || *s == '+') { if (*s == '-') minus = !minus; s++; skip(); }
      if (++depth > 24) { depth--; return fail("Too many powers"); }
      double b = power(); depth--; if (minus) b = -b;
      if (v == 0 && b <= 0) return fail(b == 0 ? "0^0 has no value" : "Cannot divide by 0");
      v = pow(v, b);
    }
    return v;
  }
  double angle(double a) { return deg ? fmod(a, 360) * M_PI / 180 : a; }
  static double tidy(double v, double a) { return fabs(v) < 4e-16 * (fabs(a) > 1 ? fabs(a) : 1) ? 0 : v; }     // sin(pi) is 0
  double atom() {
    skip();
    if ((*s >= '0' && *s <= '9') || *s == '.') {
      char b[40]; int n = 0; bool digit = false;
      auto digits = [&] { while (*s >= '0' && *s <= '9') { digit = true; if (n < 30) b[n++] = *s; s++; } };
      digits(); if (*s == '.') { if (n < 30) b[n++] = '.'; s++; digits(); }
      if (!digit) return fail("Check the typing");
      if (*s == 'E') { const char *t = s + 1; if (*t == '-' || *t == '+') t++; if (*t < '0' || *t > '9') return fail("Finish the x10 power"); b[n++] = 'e'; s++; if (*s == '-' || *s == '+') b[n++] = *s++; int k = 0; while (*s >= '0' && *s <= '9') { if (k++ < 4) b[n++] = *s; s++; } }
      if (*s == '.') return fail("Check the typing");
      b[n] = 0; return strtod(b, nullptr);
    }
    if (*s == '(') { s++; double v = sum(); skip(); if (*s == ')') s++; else if (*s) fail("Check the brackets"); return v; }
    static const char *const NAME[] = {"asin", "acos", "atan", "sqrt", "sin", "cos", "tan", "log", "abs", "Ans", "ln", "pi", "x", "e"};
    int f = -1; for (int i = 0; i < 14 && f < 0; i++) if (!strncmp(s, NAME[i], strlen(NAME[i]))) f = i;
    if (f < 0) return fail(*s ? "Check the typing" : "Not finished");
    s += strlen(NAME[f]);
    switch (f) { case 9: return ans; case 11: return M_PI; case 12: return x; case 13: return M_E; }
    skip(); if (*s != '(') return fail("Needs a bracket (");
    double a = atom(); if (error) return NAN;
    if (f >= 4 && f <= 6 && fabs(a) > 1e9) return fail("Angle too big");       // no digits would be left
    switch (f) {
      case 0: case 1: { if (a < -1 || a > 1) return fail("Not a real number"); double r = f ? acos(a) : asin(a); return deg ? r * 180 / M_PI : r; }
      case 2: return deg ? atan(a) * 180 / M_PI : atan(a);
      case 3: return a < 0 ? fail("Not a real number") : sqrt(a);
      case 4: return tidy(sin(angle(a)), angle(a));
      case 5: return tidy(cos(angle(a)), angle(a));
      case 6: { double c = tidy(cos(angle(a)), angle(a)); return c == 0 ? fail("tan has no value here") : tidy(sin(angle(a)), angle(a)) / c; }
      case 7: return a <= 0 ? fail("log needs more than 0") : log10(a);
      case 8: return fabs(a);
      default: return a <= 0 ? fail("ln needs more than 0") : log(a);
    }
  }
};
