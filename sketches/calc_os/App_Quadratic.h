// Example of a feature that asks for numbers and shows worked steps in LaTeX: ax^2 + bx + c = 0.
#pragma once
#include "Calc.h"

class QuadraticApp : public App {
  double a = 1, b = -5, c = 6; int page = 0;
  void ask() {
    calc.askNumber("Number a (with x squared)", [this](double v) {
      if (v == 0) { calc.message("a cannot be 0"); return; }
      a = v; calc.askNumber("Number b (with x)", [this](double w) { b = w; calc.askNumber("Number c (alone)", [this](double u) { c = u; page = 0; }); });
    });
  }
 public:
  QuadraticApp() : App("Quadr.") {}
  void open() override { page = 0; ask(); }
  void draw() override {
    char s[160], x1[24], x2[24]; double d = b * b - 4 * a * c, q = sqrt(fabs(d)) / (2 * a), p = b ? -b / (2 * a) : 0;
    calc.title("Quadratic");
    if (page == 0) {
      snprintf(s, sizeof s, "(%.4g)x^2 + (%.4g)x + (%.4g) = 0", a, b, c); calc.m.mathCentered(19, s);
      snprintf(s, sizeof s, "\\Delta = b^2-4ac = %.6g", d); calc.m.mathCentered(34, s);
      calc.m.small(4, 55, "6: next   5: new numbers   hold 0: menu", 2);
    } else {
      calc.m.mathCentered(24, "x = \\frac{-b \\pm \\sqrt{\\Delta}}{2a}");
      if (d > 0) { snprintf(x1, sizeof x1, "%.6g", p + q); snprintf(x2, sizeof x2, "%.6g", p - q); snprintf(s, sizeof s, "x_1 = %s \\quad x_2 = %s", x1, x2); }
      else if (d == 0) snprintf(s, sizeof s, "x = %.6g", p);
      else snprintf(s, sizeof s, "x = %.5g \\pm %.5gi", p, fabs(q));
      calc.m.mathCentered(50, s);
    }
  }
  void key(char k) override { if (k == '6' || k == KEY_EXE) page = 1; else if (k == '4') page = 0; else if (k == '5') { ask(); return; } else return; calc.redraw(); }
};
