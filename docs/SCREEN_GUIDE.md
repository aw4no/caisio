# How to draw clean screens (for people and AI assistants)

The screen is tiny: **192 x 63 pixels, 4 greys**. These rules produced every picture in this repository.

![Examples](screen-guide.png)

## Workflow

1. **Check the maths first** with algebra software or a numeric test. For a differential equation, substitute the answer
   back in and check the boundary and starting conditions.
2. **Copy `sketches/screen_template`** and rename the folder and `.ino` file together. Write one function per page.
3. **Preview it on a computer:** `python3 tools/preview/preview.py sketches/your_sketch --times 1,9,18 -o out.png`
4. **Look at the picture** and fix overlaps, clipped text and crowded pages. Do not skip this: code that looks right often
   is one pixel off.
5. Upload it, then ask the owner how it looks. The preview does not show speed, blur or real contrast.

## Layout

| Rule | Value |
|---|---|
| Characters | 6 px wide, 7 px high, so **about 31 per line** |
| Title bar | y = 0 to 9, black with white text |
| Text rows under a title | y = 14, 27, 40, 53. **Four rows at most** |
| Left margin | x = 4 |
| Graph page | Graph in x = 0 to 128, numbers in x = 133 to 191 (9 characters) |
| Fraction | 9 px above and below its bar |

- One idea per page. Split a long solution: problem, one page per step, answer, graph.
- Put final answers in a box on their own page.
- No keypad yet, so pages must change by themselves: about 8 s for a short page, 12 s for a full one.

## Greys

| Value | Use |
|---|---|
| 3 black | Text, main curve, anything important |
| 2 dark grey | Axes, envelopes, recent trail |
| 1 light grey | Fills, old trail, starting curve |
| 0 white | Background, or text on a black bar |

Never write text in grey 1.

## Maths text

`MathText.h` reads **LaTeX**. Use a raw string, `R"(...)"`, so backslashes do not need doubling:

```cpp
m.mathCentered(37, R"(\int_0^\infty e^{-x^2}\,dx = \frac{\sqrt{\pi}}{2})");   // centred on row 37, below a title
int x = m.math(4, 20, R"(m\ddot{x} + kx = 0)");                                // y is the top of a capital letter
MathText::Box b = m.mathBox(R"(\frac{a}{b})");                                 // size: b.w wide, b.up above, b.dn below
```

`mathCentered` switches to the small font when a formula is too wide or tall. Leave `m.mathBox(...).up` rows free above
the baseline, which is y + 6. For plain lines, `m.text(4, 14, "0 ≤ x ≤ π, u_t = 3u_{xx}")` takes symbols typed directly.
Anything unknown shows as an empty box and raises `m.problems()`. **Full list: [MATHS_SYMBOLS.md](MATHS_SYMBOLS.md).**

## Animation

- Draw the **whole** frame every time: `lcd.clear()`, draw, then `show(page)` from the template. It sends only what
  changed, plus the whole picture now and then, because the screen cannot report lost data.
- Work out positions from **time**, not from a frame counter. Speed then stays right when frames are slow.
- Use `float` and `sinf`, `expf`, `sqrtf`. The ESP32-S3 handles `float` in hardware but not `double`.
- For differential equations use RK4 with small steps. Show a quantity that should stay constant, such as energy, as a check.
- Clamp or clip values before drawing, so a curve that shoots off cannot wrap around.
- Avoid long `delay()` calls: the BOOT button stops responding.

## Do not

- Drive the screen before holding IO7 LOW.
- Go above 250 kHz SPI with long hand-soldered wires, or far from contrast 123, without testing on the real unit.
- Say the calculator "solved" something when the page is a prepared solution.
- Add Wi-Fi, Bluetooth, a camera or hidden notes. This must stay an honest learning tool.
