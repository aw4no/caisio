# For AI assistants

Goal: a cheap graphing calculator for low-income students in Vietnam, built from an fx-880BTG clone (about 200,000 VND)
with an ESP32-S3 driving its original screen and keypad.

## Proven on one real unit
- Pins: RESET=7, RSTB=8, A0=9, CSB=10, SDA=11, CLK=12, VCC=3V3, GND=GND.
- `CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);` (order: CS, A0, RSTB, CLK, SDA) with `SPIClass lcdSpi(FSPI);`
- Hold IO7 LOW before driving the screen, or two chips fight over the same wires.
- The owner reported every stage of `screen_takeover_test` working, including text from the ESP32.
- Toolchain: Arduino IDE 2.3.11, esp32 core 3.3.12, library 1.8.0 with the `HEX` fix.

## Changing keys or screens (simplest)
Edit only `sketches/my_calculator/my_calculator.ino` and follow the rules in its `AI_PROMPT.txt`.

## Adding a bigger feature
Follow `docs/FRAMEWORK.md`: one new file in `sketches/calc_os` plus two lines in `calc_os.ino`. Do not change the framework files
for an ordinary feature. Preview with `--keys` and look at the picture before handing it over.

## Making screens
To show an answer or a worked solution, write normal Markdown with LaTeX and follow `docs/ANY_AI.md`: no code is needed.
For a new sketch or animation, read `docs/SCREEN_GUIDE.md` and `docs/MATHS_SYMBOLS.md` first. Write maths as LaTeX with `m.mathCentered` or `m.math`. Copy `sketches/screen_template`, then always render and look at the result before
handing it over: `python3 tools/preview/preview.py sketches/NAME --times 1,9,18 -o out.png`

## Never do this
- Never set IO13 or IO14 LOW. That pad is joined to 3V3, so it is a short circuit, not a power switch.
- Do not restart the screen by hand after Casio mode. Use `casioReturn()`, which restarts the ESP32.
- Do not keep received text through a swap.

## Not proven
- `sketches/esp32_features` on real hardware. It has only run in the preview tool, which fakes the chip's values.
- Whether the IO13/IO14 wire to the ribbon VCC pad is needed. Keep setting both HIGH until tested.
- SPI above 250 kHz is not reliable with our long wires. Demo frame rate on the real screen. Battery life.
- The rest of the keypad: KPI1 and KPI2 wires, and where KPO4 and KPO5 are. See `docs/KEYPAD.md` for the 24 keys found.
- `sketches/calc_os` and `Keys.h` on the real unit, and swapping back from the normal calculator by holding 9 (`CasioMode.h`).
- Everything in `pcb-untested/`.
- `casio_screen_recorder` was only ever run with two broken wires, so its output from that time is not evidence.

## Next steps
1. The owner is happy with the number keys for now and does not want more soldering. If he asks for more keys: avoid GPIO 26-37 (flash and PSRAM), and 0, 3, 45, 46 (boot pins).
2. Get `calc_os` running on the real unit. Fix any compile error first.
3. More apps, written with `docs/FRAMEWORK.md`.
4. LiPo, protected charger, regulator, fitting it in the case.

## Working with the owner
- Ask for a measurement before suggesting rewiring. Most time was lost to theories.
- Keep answers short, with one step at a time.
- No multimeter was available, so `wiring_check` does that job.
- Keep it free of cameras and radio features. It must not become an exam cheating tool.
