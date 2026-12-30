// Graph of y = f(x). x is always in radians. In the graph: 4 6 8 2 move, 9 zoom in, 7 zoom out, 1 fit the height,
// 3 start view, 5 trace on or off (then 4 and 6 walk along the curve), 0 change the function.
#pragma once
#include "Calc.h"

class GraphApp : public App {
  Editor f; bool plot = false, trace = false; char problem[34] = ""; double cx = 0, cy = 0, sx = 0.1, sy = 0.1; int at = 96;
  static const int TOP = 0, ROWS = 63;
  double xOf(int px) const { return cx + (px - 96) * sx; }
  double rowOf(double y) const { return 31 - (y - cy) / sy; }
  bool value(double x, double &y) const { return !Expr::eval(f.s, x, calc.ans, false, y); }
  static double niceStep(double raw) { double p = pow(10, floor(log10(raw))), m = raw / p; return (m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10) * p; }
  void fit() {
    double lo = INFINITY, hi = -INFINITY, y; for (int px = 0; px < 192; px += 2) if (value(xOf(px), y)) { lo = min(lo, y); hi = max(hi, y); }
    if (lo > hi) { calc.message("Nothing to draw here"); return; }
    if (hi - lo < 1e-9) { lo -= 1; hi += 1; }
    if (hi - lo > 1e6 * sx) { calc.message("Too tall to fit"); return; }
    cy = (lo + hi) / 2; sy = (hi - lo) / 54;
  }
 public:
  GraphApp() : App("Graph") { f.insert("sin(x)"); }
  void open() override { plot = false; problem[0] = 0; }
  void draw() override {
    if (!plot) {
      calc.title("Graph"); int e = calc.m.text(4, 26, "y = "); f.draw(e, 26, 184 - e);
      calc.m.text(4, 41, problem, 2); calc.m.small(4, 55, "x10^: symbols and x   hold x10^: draw it", 2); return;
    }
    auto &l = calc.lcd; int ax = lround(96 - cx / sx), ay = lround(rowOf(0));
    if (ay >= 0 && ay < 63) l.drawFastHLine(0, ay, 192, 1);
    if (ax >= 0 && ax < 192) l.drawFastVLine(ax, 0, 63, 1);
    double tx = niceStep(sx * 24), ty = niceStep(sy * 12);                       // marks at round numbers
    int my = constrain(ay, 1, 61), mx = constrain(ax, 1, 190);
    for (double v = ceil(xOf(0) / tx) * tx; v <= xOf(191); v += tx) l.drawFastVLine(lround(96 + (v - cx) / sx), my - 1, 3, 2);
    for (double v = ceil((cy - 31 * sy) / ty) * ty; v <= cy + 31 * sy; v += ty) l.drawFastHLine(mx - 1, lround(rowOf(v)), 3, 2);
    bool had = false; double last = 0;
    for (int px = 0; px < 192; px++) {
      double y, r; if (!value(xOf(px), y)) { had = false; continue; }
      r = constrain(rowOf(y), -1000.0, 1000.0); int a = lround(r);
      bool joined = had && !((last < 0 && r > 62) || (last > 62 && r < 0));      // do not join across a gap such as tan(x)
      if (joined && abs(a - (int)lround(last)) > 1) { int b = lround(last), t = max(0, min(a, b)), z = min(62, max(a, b)); if (z >= t) l.drawFastVLine(px, t, z - t + 1, 3); }
      else if (a >= 0 && a < 63) l.drawPixel(px, a, 3);
      last = r; had = true;
    }
    char t[64];
    if (trace) {
      double y; bool ok = value(xOf(at), y); int r = ok ? (int)lround(constrain(rowOf(y), -50.0, 100.0)) : -50;
      for (int i = 0; i < 63; i += 2) l.drawPixel(at, i, 2);
      if (r > -4 && r < 66) l.drawRect(at - 2, r - 2, 5, 5, 3);
      if (ok) snprintf(t, sizeof t, "x=%.4g  y=%.5g", xOf(at), fabs(y) < 1e-12 ? 0 : y); else snprintf(t, sizeof t, "x=%.4g  no value", xOf(at));
    } else snprintf(t, sizeof t, "x %.3g to %.3g", xOf(0), xOf(191));
    int w = 4 * strlen(t) + 3; l.fillRect(0, 0, w, 7, 0); calc.m.small(1, 1, t);
  }
  void key(char k) override {
    if (!plot) {
      if (k == KEY_EXE || k == KEY_FUNCTION) {
        double y; const char *e = Expr::eval(f.s, 0.7312, calc.ans, false, y);
        if (e && (strstr(e, "typing") || strstr(e, "bracket") || strstr(e, "Not finished") || strstr(e, "Nothing"))) snprintf(problem, sizeof problem, "%s", e);
        else { plot = true; trace = false; cx = cy = 0; sx = sy = 0.1; }
        calc.redraw();
      } else { problem[0] = 0; f.key(k); }
      return;
    }
    switch (k) {
      case '4': if (trace) at = max(0, at - 2); else cx -= 16 * sx; break;
      case '6': if (trace) at = min(191, at + 2); else cx += 16 * sx; break;
      case '8': cy += 8 * sy; break;
      case '2': case KEY_DOWN: cy -= 8 * sy; break;
      case '9': case '+': if (sx > 1e-6) { if (trace) cx = xOf(at), at = 96; sx /= 2; sy /= 2; } break;
      case '7': case '-': if (sx < 1e5) { sx *= 2; sy *= 2; } break;
      case '1': fit(); break;
      case '3': cx = cy = 0; sx = sy = 0.1; at = 96; break;
      case '5': trace = !trace; break;
      case '0': case KEY_EXE: case KEY_AC: case KEY_DELETE: case KEY_FUNCTION: plot = false; break;
      default: return;
    }
    calc.redraw();
  }
};
