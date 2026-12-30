// Reader: shows any AI's Markdown and LaTeX answer, sent from tools/send/index.html. 6 next, 4 back, 1 first page, 5 turn by itself.
// The text is kept in memory only and is erased when the user swaps to the normal calculator. Keep it that way: not for exams.
#pragma once
#include "Calc.h"
#include "MathPage.h"

class ReaderApp : public App {
  MathPage doc{calc.lcd, calc.m}; int page = 0, pages = 1; bool automatic = false; uint32_t since = 0;
  static const char *welcome() { return "# Reader\nOpen **tools/send** on the computer, paste an AI answer and press Send.\n\n# Keys\n- 6 = next, 4 = back\n- 1 = first page\n- 5 = auto on or off\n"; }
  void go(int p) { page = (p + pages) % pages; since = millis(); calc.redraw(); }
 public:
  ReaderApp() : App("Reader") { pages = doc.open(welcome()); }
  void open() override { since = millis(); }
  void draw() override { doc.draw(page); }
  void key(char k) override {
    if (k == '6' || k == KEY_DOWN || k == KEY_EXE) go(page + 1);
    else if (k == '4' || k == KEY_DELETE) go(page - 1);
    else if (k == '1') go(0);
    else if (k == '5' && !calc.repeating) { automatic = !automatic; since = millis(); calc.message(automatic ? "Turning by itself" : "Stopped", 700); return; }
    else return;
    if (automatic) { automatic = false; }
  }
  void tick() override { if (automatic && pages > 1 && millis() - since > 9000) go(page + 1); }
  bool text(const char *s) override {
    int before = calc.m.problems(); pages = doc.open(s);
    for (int i = 0; i < pages; i++) doc.draw(i);                            // try every page now, so problems show at once
    int bad = calc.m.problems() - before; automatic = pages > 1; go(0);
    if (bad) Serial.printf("OK, %d pages. Some of it could not be drawn, last: %s\n", pages, calc.m.lastProblem()); else Serial.printf("OK, %d pages, everything drawn\n", pages);
    return true;
  }
  void erase() override { pages = doc.open(welcome()); page = 0; automatic = false; }
};
