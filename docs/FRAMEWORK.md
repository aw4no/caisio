# Adding features: the calc_os framework

`sketches/calc_os` turns the calculator into a small system with a menu. Each feature is an **app**: one file that draws a
picture and reacts to keys. The framework does everything else: reading keys, sending the picture, repairing lost pixels,
menus, asking for numbers, saving settings, USB, and swapping with the normal calculator.

![Screens](calc-os.png)

**State:** tested in simulation only (30 December 2026). The key map, the wiring and the screen settings come from the real
unit. Swapping back from the normal calculator by holding 9 rests on a guess about how its chip reads keys. BOOT always works.

## Add a feature in three steps

1. Copy `App_Template.h` to `App_YourName.h` and change it.
2. In `calc_os.ino` add `#include "App_YourName.h"` at mark 1 and `new YourNameApp,` at mark 2.
3. Look at it before anyone uploads it:
   ```
   python3 tools/preview/preview.py sketches/calc_os --keys "7 shot 5 6 shot 0! shot" -o out.png
   ```
   The menu numbers follow the order in the list, so the first app you add is 7. **Open the picture and look.**

## The smallest app

```cpp
#pragma once
#include "Calc.h"

class HelloApp : public App {
  int n = 0;
 public:
  HelloApp() : App("Hello") {}                                  // menu name, 8 letters or fewer
  void draw() override { calc.title("Hello"); calc.m.textf(4, 24, "You pressed 5: %d times", n); }
  void key(char k) override { if (k == '5') { n++; calc.redraw(); } }
};
```

## What an app can have

| Function | When it runs |
|---|---|
| `void open()` | The user chose the app |
| `void draw()` | A new picture is needed. The screen is already empty |
| `void key(char k)` | A key was pressed |
| `void tick()` | About 100 times a second while the app is open, for animations and timers |
| `bool text(const char *s)` | Text came over USB. Return true to take it, and the app opens. `s` stays valid until the next text |
| `void erase()` | The user swaps to the normal calculator. Forget anything received over USB |

Only `draw()` is required.

## What the framework gives you

| Call | What it does |
|---|---|
| `calc.redraw()` | Asks for `draw()`. Call it after every change |
| `calc.title("Name")` | Black title bar, rows 0 to 9 |
| `calc.m.text(x, y, "0 ≤ x ≤ π")` | A line of text. `textf` works like `printf`. Rows at y = 14, 28, 42 look good |
| `calc.m.small(x, y, "hint", 2)` | Tiny grey text, good for hints at y = 55 |
| `calc.m.mathCentered(y, R"(\frac{a}{b})")` | LaTeX, centred on row y. See [MATHS_SYMBOLS.md](MATHS_SYMBOLS.md) |
| `calc.lcd.drawLine(x0, y0, x1, y1, 3)` | Also `drawPixel`, `drawFastHLine`, `drawFastVLine`, `drawRect`, `fillRect`, `drawCircle`. Colours: 0 empty, 1 and 2 grey, 3 black |
| `calc.askNumber("Mass (kg)", [this](double v) { m = v; })` | Asks for a number. The user may type a sum. Ask again inside `{ }` for the next one |
| `calc.choose("Shape", LIST, 5, [this](int i) { ... })` | Menu on the number keys. `LIST` must be `static const char *const LIST[]` |
| `calc.message("Saved")` | A short note over the picture |
| `calc.save("mass", m)` `calc.load("mass", 1.0)` | Numbers that stay without power. Save when something changes, never in `tick()` |
| `calc.ans` `calc.degrees` | The last answer, and the angle setting |
| `Editor line;` `line.key(k)` `line.draw(4, 26)` `line.s` | A line of maths the user types, with the symbols menu |
| `Expr::eval(line.s, x, calc.ans, calc.degrees, y)` | Works it out into `y`. Returns `nullptr`, or a message to show |
| `Expr::format(buffer, sizeof buffer, y)` | The number as text for `m.text` |
| `calc.home()` `calc.open(app)` `calc.casio()` | Menu, another app, normal calculator |

## Keys

| Key | What `key()` gets | |
|---|---|---|
| 0 to 9, . + - x / | `'0'` ... `'9'`, `'.'` `'+'` `'-'` `'*'` `'/'` | |
| EXE, or **hold x10^** | `KEY_EXE` | |
| DEL, or **hold .** | `KEY_DELETE` | |
| x10^ | `KEY_INSERT` | `Editor` opens the symbols menu |
| AC, FORMAT, DOWN, SHIFT, VARIABLE, FUNCTION, CATALOG | `KEY_AC`, `KEY_FORMAT`, `KEY_DOWN`, ... | Only with 9 or 10 keypad wires |
| **Hold 0** | never reaches the app | Menu |
| **Hold 9** | never reaches the app | Normal calculator |

- **Make every feature work with 0 to 9, . and x10^ alone.** Some units have only 7 keypad wires. Use the others as extras.
- 8, 2, 4, 6 mean up, down, left, right, and 5 means OK or start, as they sit on the keypad.
- The real arrows, OK, HOME and the rows x to log and Ans to ) do **not** work. See [KEYPAD.md](KEYPAD.md).
- A key held down repeats, except 0, 9, . and x10^. `calc.repeating` is true for those repeats.

## Rules

1. Never wait: no `delay()` and no long loops in an app. For time, compare `millis()` in `tick()`.
2. Never call `lcd.display()`, `lcd.begin()`, `pinMode()` or `digitalWrite()` on pins 5 to 18, 39, 40, 42 or 44.
   The framework needs them, and pin 7 stops two chips fighting over the same wires.
   Never set 13 or 14 LOW: that is a short circuit. Coming back from the normal calculator restarts the ESP32, on purpose.
3. `draw()` only draws. Do not change values or open menus in it.
4. Text for the screen goes in `snprintf(buffer, sizeof buffer, ...)`, never `sprintf` or `String`.
5. Stay inside 192 x 63 and check in the picture that no text is cut off at the right. Under a title you have rows 11 to 62: four lines of text.
6. Arduino already owns some words. Do not use `BIN`, `HEX`, `DEC`, `B1`, `F`, `word`, `bit` or `degrees` as your own names.
7. **Not for exams.** No Wi-Fi, Bluetooth or camera. Received text stays in memory only, `erase()` must forget it, and nothing
   may hide what the device is. Do not add stored notes, and keep the start message.
8. Say plainly what you tested and what you did not. The preview uses stand-in Arduino files, so a real compile can still fail.

## Files

| File | What is in it |
|---|---|
| `calc_os.ino` | The list of apps |
| `Calc.h` | The framework: main loop, menus, USB, painting, mode switch |
| `Keys.h` | Reads the keypad every 8 ms in the background |
| `CasioMode.h` | Lets the normal calculator run and notices a held 9 |
| `Expr.h` | Works out typed maths |
| `MathText.h`, `MathSymbols.h`, `MathPage.h` | LaTeX, symbols, Markdown pages |
| `App_*.h` | The apps. `App_Quadratic.h` is a good example of questions and worked steps |

`MathText.h`, `MathSymbols.h`, `MathPage.h` and `CasioMode.h` are copies. Edit the originals, then run `tools/sync_headers.py`.

## Preview keys

`--keys` takes keys in order: `0-9 . + - x / = E DEL AC SHIFT VAR FUN CAT DOWN FMT`. `E` is x10^, `0!` holds a key, `9!!` holds it
4 seconds, `w2` waits 2 seconds, `shot` takes a picture. Add `--text answer.md` to send text over USB.
