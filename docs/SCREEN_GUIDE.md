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

`MathText.h` takes normal UTF-8:

```cpp
m.text(4, 14, "u_t = 3u_{xx}   0<x<π");   // _ lowers, ^ raises, {} groups
m.text(4, 27, "e^{-27t} sin 3x");
int x = m.fraction(4, 50, "dy", "dx");      // returns the next free x
m.text(x, 47, "= x-y");
```

It has θ μ π Σ ω ∞ ± ° λ β → α γ Δ φ σ ∂ ≤ ≥ ≠ · ≈ ∫, plus `root`, `integral`, `title`, `box` and `arrow`.
Unknown symbols leave a blank space, so check the preview. The small raised and lowered font has digits, all lowercase
letters and most symbols, but not these capitals: G H I J K O Q S U W X Y Z.

## Animation

- Draw the **whole** frame every time: `lcd.clear()`, draw, `lcd.display()`. The library sends only what changed.
- Work out positions from **time**, not from a frame counter. Speed then stays right when frames are slow.
- Use `float` and `sinf`, `expf`, `sqrtf`. The ESP32-S3 handles `float` in hardware but not `double`.
- For differential equations use RK4 with small steps. Show a quantity that should stay constant, such as energy, as a check.
- Clamp or clip values before drawing, so a curve that shoots off cannot wrap around.
- Avoid long `delay()` calls: the BOOT button stops responding.

## Do not

- Drive the screen before holding IO7 LOW.
- Go above 1 MHz SPI, or far from contrast 123, without testing on the real unit.
- Say the calculator "solved" something when the page is a prepared solution.
- Add Wi-Fi, Bluetooth, a camera or hidden notes. This must stay an honest learning tool.
