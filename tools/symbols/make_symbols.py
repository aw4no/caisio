#!/usr/bin/env python3
"""Makes MathSymbols.h from the public domain X11 fonts 6x12 and 4x6 plus small_glyphs.txt.

  python3 tools/symbols/make_symbols.py /usr/share/fonts/X11/misc      (Debian/Ubuntu package: xfonts-base)
"""
import pathlib, sys, unicodedata
import pcf
HERE = pathlib.Path(__file__).resolve().parent
fonts = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/X11/misc")
RANGES = [(0xA1, 0xFF), (0x110, 0x111), (0x126, 0x127), (0x131, 0x131), (0x237, 0x237), (0x370, 0x3FF), (0x2010, 0x205E), (0x2070, 0x209C), (0x2100, 0x218F),
          (0x2190, 0x21FF), (0x2200, 0x22FF), (0x2300, 0x23FF), (0x25A0, 0x25FF), (0x2605, 0x2606), (0x2660, 0x2667), (0x2713, 0x2717), (0x27C0, 0x27FF), (0x2A00, 0x2AFF)]
ok = lambda c: any(a <= c <= b for a, b in RANGES)

def cell(g, height, ascent, width):               # rows of a fixed cell, bit 7 = left pixel
    left, asc, _, rows = g; out = [0] * height
    for y, r in enumerate(rows):
        yy = y + ascent - asc
        for x, v in enumerate(r):
            if v and 0 <= yy < height and 0 <= x + left < width: out[yy] |= 0x80 >> (x + left)
    return out

big = {c: cell(g, 12, 10, 8) for c, g in pcf.load(fonts / "6x12.pcf.gz").items() if ok(c)}
def art(*rows): return [sum(0x80 >> i for i, v in enumerate(r) if v == "#") for r in rows]
big[ord("V")] = art(*["....."] * 3, "#...#", "#...#", "#...#", ".#.#.", ".#.#.", "..#..", "..#..", ".....", ".....")   # the library's V looks like U
big[ord("|")] = art(".....", *["..#.."] * 10, ".....")                                 # and its | is broken in the middle
big[0x27C2] = big[0x22A5]                                                             # perpendicular
for line in (HERE / "big_glyphs.txt").read_text(encoding="utf-8").splitlines():
    if line.startswith("# "): continue
    ch, first, *rows = line.split(" ")
    big[ord(ch)] = art(*["."] * int(first), *rows, *["."] * (12 - int(first) - len(rows)))
MARKS = {0x300: (".#...", "..#.."), 0x301: ("...#.", "..#.."), 0x303: (".##.#", "#.##."), 0x309: ("..##.", "..#.."), 0x302: ("..#..", ".#.#."), 0x306: (".#.#.", "..#..")}
latin = pcf.load(fonts / "6x12.pcf.gz")
for ch in "ăâêôơưàáảãạằắẳẵặầấẩẫậèéẻẽẹềếểễệìíỉĩịòóỏõọồốổỗộờớởỡợùúủũụừứửữựỳýỷỹỵ":
    for v in (ch, ch.upper()):
        base, *marks = map(ord, unicodedata.normalize("NFD", v)); up = v != ch
        g = cell(latin[0x131 if base == 105 else base], 12, 10, 8); top = 3 if up else 5
        above = sorted((m for m in marks if m in MARKS), key=lambda m: m not in (0x302, 0x306))        # hat or breve sits lowest
        for i, m in enumerate(above):
            a = art(*MARKS[m]); y, dx = top - 3 - 2 * i, 0
            if y < 0: y, dx = 0, 3 if i else 0                                        # no room above a capital: side by side
            for k in range(2): g[y + k] |= a[k] >> dx if dx else a[k] << (2 if up and len(above) == 2 else 0) & 255
        if 0x323 in marks: g[11] |= 0x20
        if 0x31B in marks: g[top - 1] |= 0x04; g[top] |= 0x08
        big[ord(v)] = g
for c in (0x110, 0x111): big[c] = cell(latin[c], 12, 10, 8)
small = {c: cell(g, 6, 5, 8) for c, g in pcf.load(fonts / "4x6.pcf.gz").items() if ok(c) or 33 <= c < 127}
for line in (HERE / "small_glyphs.txt").read_text(encoding="utf-8").splitlines():
    if line.startswith("# ") : continue
    ch, *rows = line.split(" ")
    small[ord(ch)] = art(*rows, ".")
blank = [c for c in big if not any(big[c])]; [big.pop(c) for c in blank]
small = {c: r for c, r in small.items() if any(r)}

def table(name, d, n):
    items = ["{0x%04X,{%s}}" % (c, ",".join("%d" % v for v in d[c])) for c in sorted(d)]
    lines = [", ".join(items[i:i + 4]) for i in range(0, len(items), 4)]
    return f"struct {name}Glyph {{ uint16_t code; uint8_t row[{n}]; }};\nstatic const {name}Glyph {name.upper()}_GLYPHS[] = {{\n  " + ",\n  ".join(lines) + "};\n"
text = ("// Made by tools/symbols/make_symbols.py. Do not edit.\n// Shapes: X11 misc-fixed fonts 6x12 and 4x6 (public domain), plus small hand-drawn ones (MIT).\n"
        "// Sorted by Unicode number. Bit 7 is the left pixel. Big: 12 rows, row 9 is the baseline. Small: 6 rows, row 4 is the baseline.\n"
        "#pragma once\n#include <stdint.h>\n" + table("Big", big, 12) + table("Small", small, 6))
for sketch in ("screen_template", "esp32_features", "maths_symbols", "ai_screen"):
    p = HERE.parents[1] / "sketches" / sketch
    p.mkdir(exist_ok=True); (p / "MathSymbols.h").write_text(text)
print(len(big), "normal and", len(small), "small symbols,", len(text) // 1024, "KB of source")
