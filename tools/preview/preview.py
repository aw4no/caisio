#!/usr/bin/env python3
"""See a sketch's screens on a computer, without the calculator.

  python3 tools/preview/preview.py sketches/screen_template --times 1,9,18 -o out.png

Needs Python 3 with Pillow, g++ and git. The screen library is downloaded once into tools/preview/.cache.
--times  seconds after start to photograph      --press  seconds at which BOOT is tapped
--scale  size of each pixel (default 3)         --library  use your own copy of the library
--text   an AI answer to show, for sketches/ai_screen and calc_os (its pages change every 9 s)
--keys   keys to press, for sketches/calc_os, instead of --times. Example:  --keys "1 shot 5 x 3 = shot 0! shot"
         keys: 0-9 . + - x / = E (x10^) DEL AC SHIFT VAR FUN CAT DOWN FMT.  0! holds a key, 9!! holds it for 4 seconds,
         w2 waits 2 seconds, shot takes a picture
The sketch must call its screen object `lcd`. Colours are a guess at the real panel; speed is not simulated.
"""
import argparse, os, pathlib, subprocess, sys, tempfile
from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
URL = "https://github.com/tkhoi0821-svg/Casio-classwiz-880BTG-lib"
MAIN = r'''
#include <Arduino.h>
#include <SPI.h>
#include <Ticker.h>
#include <unistd.h>
#include "%s"
SPIClass SPI; SerialStub Serial; EspStub ESP;
static const double SHOTS[] = {%s}, TAPS[] = {%s -1};
struct Press { double from, to; int row, col; }; static const Press KEYS_[] = {%s {-1, -1, 0, 0}};
static double now_ = 0; static size_t taken = 0;
double simNow() { return now_; }
int simPin(int pin) {
  if (pin == 0) for (double t : TAPS) if (t >= 0 && now_ >= t * 1e6 && now_ < t * 1e6 + 120000) return LOW;
  const Press *k = nullptr; for (const Press &p : KEYS_) if (now_ >= p.from * 1e6 && now_ < p.to * 1e6) k = &p;
  bool casio = simMode[7] == INPUT;                          // the calculator's own chip runs: rows rest low, columns rest high
  if (casio && (pin == 17 || pin == 18 || pin == 15 || pin == 16)) return LOW;
  if (k && pin == k->col && (casio || (simMode[k->row] == OUTPUT && simLevel[k->row] == LOW))) return LOW;
  return HIGH;
}
void simWait(double us) {
  static double nextTick = 0; static bool inside = false;
  now_ += us;
  if (!inside && Ticker::call() && now_ >= nextTick) { inside = true; double end = now_; nextTick = now_ + Ticker::every() * 1000.0; Ticker::call()(); now_ = end; inside = false; }
  while (taken < sizeof SHOTS / sizeof SHOTS[0] && now_ >= SHOTS[taken] * 1e6) {
    for (int y = 0; y < 63; y++) for (int x = 0; x < 192; x++) putchar(lcd.getPixel(x, y));
    if (++taken == sizeof SHOTS / sizeof SHOTS[0]) { fflush(stdout); _Exit(0); }
  }
}
// A restart starts the program afresh, as on the real chip: only the clock and the picture count go on.
void simRestart() {
  fflush(stdout); unsetenv("PREVIEW_TEXT"); char a[40], b[20]; snprintf(a, sizeof a, "%%.0f", now_ + 300000); snprintf(b, sizeof b, "%%zu", taken);
  fprintf(stderr, "[restart at %%.1f s]\n", now_ / 1e6); execl("/proc/self/exe", "sim", a, b, (char *)nullptr); _Exit(9);
}
int main(int argc, char **argv) {
  if (argc > 2) { now_ = atof(argv[1]); taken = atoi(argv[2]); }
  setup(); for (;;) { double t = now_; loop(); simWait(now_ - t < 5000 ? 5000 : 0); }
}
'''

ROWS, COLS = (44, 17, 18, 15, 16), (42, 39, 40, 6, 5)
NAMES = ("SHIFT VAR FUN DOWN CAT", "7 8 9 DEL AC", "4 5 6 x /", "1 2 3 + -", "0 . E FMT =")
PLACE = {n: (r, c) for r, line in zip(ROWS, NAMES) for n, c in zip(line.split(), COLS)}

def script(text):                                            # "5 x 3 = shot" -> key presses and picture times
    t, presses, shots = 3.0, [], []
    for w in text.split():
        if w == "shot": shots.append(t); continue
        if w[0] == "w" and w[1:]: t += float(w[1:]); continue
        name = w.rstrip("!"); hold = {0: 0.1, 1: 1.2, 2: 4.0}[len(w) - len(name)]
        if name not in PLACE: sys.exit(f"No key called {name}. Keys: {' '.join(PLACE)}")
        r, c = PLACE[name]; presses.append(f"{{{t}, {t + hold}, {r}, {c}}},"); t += hold + (0.9 if hold > 1 else 0.3)
    return "".join(presses), shots or [t]

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("sketch"); p.add_argument("--times", default="2"); p.add_argument("--press", default="")
    p.add_argument("-o", "--output", default="preview.png"); p.add_argument("--scale", type=int, default=3)
    p.add_argument("--columns", type=int, default=2); p.add_argument("--library"); p.add_argument("--keys"); p.add_argument("--text")
    a = p.parse_args()
    ino = pathlib.Path(a.sketch).resolve()
    if ino.is_dir(): ino = ino / (ino.name + ".ino")
    if not ino.exists(): sys.exit(f"No sketch at {ino}")
    lib = pathlib.Path(a.library).resolve() if a.library else HERE / ".cache" / "library"
    if not (lib / "src").exists():
        subprocess.run(["git", "clone", "-q", "--depth", "1", URL, str(lib)], check=True)
    times = sorted(float(t) for t in a.times.split(",")); presses = ""
    if a.keys: presses, times = script(a.keys)
    taps = "".join(f"{float(t)}," for t in a.press.split(",") if t)
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d); (d / "main.cpp").write_text(MAIN % (ino, ",".join(map(str, times)), taps, presses))
        r = subprocess.run(["g++", "-std=c++17", "-O1", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", f"-I{HERE/'stubs'}", f"-I{lib/'src'}", f"-I{ino.parent}",
                            str(d / "main.cpp"), str(lib / "src" / "CasioST75256.cpp"), "-o", str(d / "sim")], text=True, capture_output=True)
        if r.returncode: sys.exit(r.stderr[:4000])
        r = subprocess.run([str(d / "sim")], capture_output=True, timeout=300,
                           env={**os.environ, **({"PREVIEW_TEXT": a.text} if a.text else {})})
        if a.text: print(r.stderr.decode(errors="replace").strip())
    size = 192 * 63
    if r.returncode or len(r.stdout) != size * len(times): sys.exit("The sketch crashed:\n" + r.stderr.decode(errors="replace")[-3000:])
    shades = [(200, 210, 190), (140, 150, 130), (85, 92, 78), (25, 28, 22)]; s, g = a.scale, 8
    cols = min(a.columns, len(times)); rows = -(-len(times) // cols)
    sheet = Image.new("RGB", (cols * (192 * s + g) + g, rows * (63 * s + g) + g), (60, 60, 60))
    for i in range(len(times)):
        im = Image.new("RGB", (192, 63)); im.putdata([shades[v] for v in r.stdout[i * size:(i + 1) * size]])
        sheet.paste(im.resize((192 * s, 63 * s), Image.NEAREST), (g + i % cols * (192 * s + g), g + i // cols * (63 * s + g)))
    sheet.save(a.output); print(f"Saved {len(times)} screens to {a.output}")

if __name__ == "__main__":
    main()
