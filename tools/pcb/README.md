# PCB generator

Rebuilds the untested board in `pcb-untested/`. **That board has never been made**, and its screen pads do not suit the bare
calculator screen.

Needs Linux, KiCad 7 with its libraries and Python module, gcc, numpy, Pillow, poppler (`pdfunite`), librsvg (`rsvg-convert`) and zip.
Work in a copy, because it writes many files:

```sh
cp -r tools/pcb /tmp/pcb && cd /tmp/pcb && mkdir -p graphcalc gerber out
gcc -O3 -march=native -shared -fPIC -o r.so r.c -lm
bash build.sh        # about 9 minutes on two cores
```

| File | Purpose |
|---|---|
| `design.py` | Key positions, parts and connections. **Edit this one** |
| `pcb.py`, `r.c` | Places parts and routes the tracks |
| `sch.py`, `chk.py` | Makes the schematic, then checks it matches the board |
| `check_gaps.py` | Separate check for tracks that touch |

Last result: 0 unconnected pads, schematic and board match, smallest gap between tracks 0.22 mm (rule: 0.2). KiCad reports
136 messages, all about silkscreen or footprint libraries. The router log ends with "5 conflicting nets": its own spacing test is
stricter than the rule, and neither KiCad nor `check_gaps.py` finds a fault. The build stops routing after a time limit, so a slower
computer may give a worse board. Always read these numbers again.
