#!/usr/bin/env python3
"""See a sketch's screens on a computer, without the calculator.

  python3 tools/preview/preview.py sketches/screen_template --times 1,9,18 -o out.png

Needs Python 3 with Pillow, g++ and git. The screen library is downloaded once into tools/preview/.cache.
--times  seconds after start to photograph      --press  seconds at which BOOT is tapped
--scale  size of each pixel (default 3)         --library  use your own copy of the library
--text   an AI answer to show, for sketches/ai_screen (pages change every 9 s)
The sketch must call its screen object `lcd`. Colours are a guess at the real panel; speed is not simulated.
"""
import argparse, os, pathlib, subprocess, sys, tempfile
from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
URL = "https://github.com/tkhoi0821-svg/Casio-classwiz-880BTG-lib"
MAIN = r'''
#include <Arduino.h>
#include <SPI.h>
#include "%s"
SPIClass SPI; SerialStub Serial; EspStub ESP;
static const double SHOTS[] = {%s}, TAPS[] = {%s -1};
static double now_ = 0; static size_t taken = 0;
double simNow() { return now_; }
int simPin(int pin) { if (pin == 0) for (double t : TAPS) if (t >= 0 && now_ >= t * 1e6 && now_ < t * 1e6 + 120000) return LOW; return HIGH; }
void simWait(double us) {
  now_ += us;
  while (taken < sizeof SHOTS / sizeof SHOTS[0] && now_ >= SHOTS[taken] * 1e6) {
    for (int y = 0; y < 63; y++) for (int x = 0; x < 192; x++) putchar(lcd.getPixel(x, y));
    if (++taken == sizeof SHOTS / sizeof SHOTS[0]) { fflush(stdout); _Exit(0); }
  }
}
int main() { setup(); for (;;) { double t = now_; loop(); simWait(now_ - t < 30000 ? 30000 : 0); } }
'''

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("sketch"); p.add_argument("--times", default="2"); p.add_argument("--press", default="")
    p.add_argument("-o", "--output", default="preview.png"); p.add_argument("--scale", type=int, default=3)
    p.add_argument("--columns", type=int, default=2); p.add_argument("--library"); p.add_argument("--text")
    a = p.parse_args()
    ino = pathlib.Path(a.sketch).resolve()
    if ino.is_dir(): ino = ino / (ino.name + ".ino")
    if not ino.exists(): sys.exit(f"No sketch at {ino}")
    lib = pathlib.Path(a.library).resolve() if a.library else HERE / ".cache" / "library"
    if not (lib / "src").exists():
        subprocess.run(["git", "clone", "-q", "--depth", "1", URL, str(lib)], check=True)
    times = sorted(float(t) for t in a.times.split(","))
    taps = "".join(f"{float(t)}," for t in a.press.split(",") if t)
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d); (d / "main.cpp").write_text(MAIN % (ino, ",".join(map(str, times)), taps))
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
