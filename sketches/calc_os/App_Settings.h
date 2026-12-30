// Settings: angle unit and screen contrast.
#pragma once
#include "Calc.h"

class SettingsApp : public App {
 public:
  SettingsApp() : App("Settings") {}
  void draw() override {
    calc.title("Settings");
    calc.m.textf(4, 16, "5: angles in %s", calc.degrees ? "degrees" : "radians");
    calc.m.textf(4, 30, "4, 6: contrast %d", calc.contrast());
    calc.m.text(4, 50, "Not for exams. No radio used.", 2);
  }
  void key(char k) override {
    if (k == '5') calc.setDegrees(!calc.degrees); else if (k == '4') calc.contrast(calc.contrast() - 2); else if (k == '6') calc.contrast(calc.contrast() + 2);
  }
};
