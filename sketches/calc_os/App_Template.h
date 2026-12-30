// COPY THIS FILE to make a feature: App_YourName.h. Then add two lines to calc_os.ino (see the comments there).
#pragma once
#include "Calc.h"

class TemplateApp : public App {
  int count = 0;                                  // whatever the app needs to remember
 public:
  TemplateApp() : App("Counter") {}               // name in the menu, 8 letters or fewer

  void open() override { count = calc.load("count", 0); }          // load() and save() keep numbers when the power is off

  void draw() override {                          // rows 11 to 62 are free under the title. x goes from 0 to 191
    calc.title("Counter");
    calc.m.textf(4, 20, "Count: %d", count);
    calc.m.text(4, 36, "8 = up   2 = down");
    calc.m.text(4, 50, "5 = set   hold 0 = menu");
  }

  void key(char k) override {
    if (k == '8') count++;
    else if (k == '2') count--;
    else if (k == '5') { calc.askNumber("New count", [this](double v) { count = v; calc.save("count", count); }); return; }
    else return;
    calc.save("count", count); calc.redraw();     // after any change, ask for a new picture
  }
};
