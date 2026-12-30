// calc_os: the calculator's own small system. Features are apps: one file each, listed below.
// Keys anywhere: hold 0 = menu, hold 9 = normal calculator (hold 9 there for 2 seconds, or tap BOOT, to come back).
//                x10^ = symbols, hold x10^ = EXE, hold . = delete. So 7 keypad wires are enough.
// Making a feature: copy App_Template.h, then add it in the TWO places marked below. Guide: docs/FRAMEWORK.md
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Coin cells out.
#include "Calc.h"
#include "App_Calculator.h"
#include "App_Graph.h"
#include "App_Reader.h"
#include "App_Quadratic.h"
#include "App_Settings.h"
#include "App_Template.h"
// 1. ADD YOUR FILE HERE:  #include "App_YourName.h"

#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16 * 1024);        // deeply nested formulas need more room than the usual 8 KB
#endif

App *const APPS[] = {
  new CalculatorApp, new GraphApp, new ReaderApp, new QuadraticApp, new SettingsApp, new TemplateApp,
  // 2. ADD YOUR APP HERE:  new YourNameApp,
};

CasioST75256 &lcd = calc.lcd;               // the preview tool looks for this name

void setup() { calc.begin(APPS, sizeof APPS / sizeof APPS[0]); }
void loop() { calc.run(); }
