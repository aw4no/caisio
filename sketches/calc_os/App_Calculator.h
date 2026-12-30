// Calculator: type a sum, EXE (or hold x10^) works it out. FORMAT turns a decimal into a fraction. Ans is the last answer.
#pragma once
#include "Calc.h"

class CalculatorApp : public App {
  Editor line; char before[100] = "", beforeResult[48] = "", result[48] = ""; bool done = false, bad = false, asFraction = false; double value = 0;
  void show() {
    long n, d;
    if (asFraction && Expr::fraction(value, n, d) && d > 1) snprintf(result, sizeof result, "%ld/%ld", n, d); else { asFraction = false; Expr::format(result, sizeof result, value); }
  }
 public:
  CalculatorApp() : App("Calc") {}
  void draw() override {
    calc.title("Calculator");
    if (before[0]) {                                                  // the sum before this one, small
      char b[260]; Editor::pretty(before, b, sizeof b); strncat(b, " = ", sizeof b - strlen(b) - 1); strncat(b, beforeResult, sizeof b - strlen(b) - 1);
      if (calc.m.width(b) < 186) calc.m.text(4, 13, b, 2);
    }
    line.draw(4, 28, 182, 3, !done);
    if (result[0]) { int w = calc.m.width(result); if (bad) calc.m.text(4, 42, result, 2); else calc.m.text(186 - w, 41, result); }
    calc.m.small(4, 56, done && !bad ? "FORMAT: fraction   hold 0: menu" : "x10^: symbols   hold x10^: =   hold .: delete", 2);
  }
  void key(char k) override {
    if (k == KEY_EXE) {
      if (done || !line.s[0]) return;
      const char *e = Expr::eval(line.s, 0, calc.ans, calc.degrees, value); bad = e;
      if (e) snprintf(result, sizeof result, "%s", e); else { calc.ans = value; done = true; asFraction = false; show(); }
    } else if (k == KEY_FORMAT) { if (!done || bad) return; asFraction = !asFraction; show(); }
    else {
      if (k == KEY_FUNCTION || k == KEY_DOWN) return;
      if (done) {                                                     // start a new sum, going on from the answer if it is + - x /
        snprintf(before, sizeof before, "%s", line.s); snprintf(beforeResult, sizeof beforeResult, "%s", result); line.clear(); done = false; result[0] = 0;
        if (strchr("+-*/", k)) line.insert("Ans"); if (k == KEY_DELETE || k == KEY_AC) { calc.redraw(); return; }
      }
      bad = false; result[0] = 0; line.key(k); return;
    }
    calc.redraw();
  }
};
