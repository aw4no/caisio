# Casio fx-880BTG clone + ESP32-S3

Use the screen of a cheap fx-880BTG-style calculator as an ESP32-S3 display. The goal is a low-cost graphing
calculator for students in Vietnam who cannot afford a TI. Free to use, copy and change (MIT).

![Maths on the calculator's screen](docs/hard-maths-preview.png)

*Rendered on a computer by running the sketch with the real screen library.*

## Status (29 December 2026)

| Part | State |
|---|---|
| ESP32 draws on the original screen | **Works** on one real unit |
| Maths and graphing demos | Written; every screen checked in simulation |
| Reading the original keypad | **24 keys found** on one real unit. 7 wires are enough for 0 to 9, see [docs/KEYPAD.md](docs/KEYPAD.md). Most arrows and two rows still missing |
| Calculator software (`calc_os`) | Written, checked in simulation, not yet run on the real unit |
| Battery and fitting it in the case | Not started |
| Custom 67 x 100 mm PCB | **Designed, never built or tested.** See the warning below |

Everything here comes from **one** calculator. Its board is marked `NEW SCI-2401,VER:05` and `24/Jan-2024`.
It is a clone, not a genuine Casio. Check the marking on yours: another version may be wired differently.

## Wiring

![Wiring](docs/wiring-map.png)

| Calculator pad | ESP32-S3 | Purpose |
|---|---|---|
| RESET | IO7 | Held LOW to keep the calculator's own chip off |
| RSTB | IO8 | Screen reset |
| A0 | IO9 | Command (low) or data (high) |
| CSB | IO10 | Screen chip select |
| SDA | IO11 | SPI data |
| CLK | IO12 | SPI clock |
| VCC (pad near R1 and RESET) | 3V3 | Power, **3.3 V only** |
| GND | GND | Ground |

Pads on a photo of the real board: [docs/wiring-photo-map.jpg](docs/wiring-photo-map.jpg)

**Use plastic-insulated wire.** Thin enamelled copper wire was our biggest problem: its clear coating can survive
soldering, so a joint looks perfect but does not conduct.

## Quick start

1. Take the coin cells out. Solder the eight wires with USB unplugged.
2. In Arduino IDE choose **ESP32S3 Dev Module** and set **USB CDC On Boot: Enabled**.
3. Install the **CasioST75256** library. If it fails to compile with an error about `HEX`, see
   [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).
4. Upload `sketches/wiring_check`, open Serial Monitor at 115200 and press the calculator's ON key when asked.
   It names loose, swapped or touching wires.
5. Upload `sketches/hard_maths_demo`.

## Sketches

| Sketch | What it does |
|---|---|
| `wiring_check` | Start here. Finds wiring faults, then shows Hello |
| `my_calculator` | **Simplest start:** one short file for what each key does and what the screen shows. Give `AI_PROMPT.txt` to any AI to change it. Simulation only so far |
| `calc_os` | **The calculator system:** menu, calculator, graphs, AI answers, swap to the normal calculator. Add your own features as apps, see [docs/FRAMEWORK.md](docs/FRAMEWORK.md). Simulation only so far |
| `screen_template` | **Copy this to make your own screens.** Includes `MathText.h` for symbols, powers and fractions |
| `ai_screen` | **Paste any AI's answer and see it on the screen.** No code needed, see [docs/ANY_AI.md](docs/ANY_AI.md) |
| `maths_symbols` | Every symbol group, then formulas from 35 topics: calculus, statics, dynamics, circuits, quantum and more |
| `esp32_features` | Chip, memory, saving to flash, two cores, temperature, contrast. Not yet run on the real board |
| `key_finder` | Shows which two pins each key joins |
| `keypad_check` | Tests every keypad wire, then maps the keys |
| `wire_check` | Shorter check of the five screen wires |
| `screen_hello` | Smallest working example |
| `hard_maths_demo` | Ten live screens: free body diagram, beam, ODEs, Fourier, 3D surface, chaos, Mandelbrot |
| `heat_flow_solution` | Full working for two heat equation problems, with live graphs |
| `screen_takeover_test` | Lets the calculator start, then takes over its screen step by step |
| `casio_screen_recorder` | Records what the calculator sends to its screen and plays it back. Experimental |

## More

- [docs/HARDWARE.md](docs/HARDWARE.md): pads, ribbon, screen commands, measurements
- [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md): blank screen and upload problems
- [docs/SCREEN_GUIDE.md](docs/SCREEN_GUIDE.md): how to draw clean maths on this screen
- [tools/preview/](tools/preview/preview.py): see a sketch's screens on a computer, without the calculator
- [tools/pcb/](tools/pcb/): the scripts that generate the PCB
- [AGENTS.md](AGENTS.md): summary for AI assistants, with what is proven and what is not
- [pcb-untested/](pcb-untested/): the custom board

## Warnings

- **The PCB has never been made.** Its seven screen pads also do not suit this calculator's bare screen, which needs
  extra capacitors. Do not order it for that screen without changing it.
- **Never connect a LiPo directly to 3V3 or VCC.** A full cell is 4.2 V. Use a protected charger and a 3.3 V regulator.
- **Do not solder onto coin cells or LiPo cells.**
- **Not for exams.** A modified calculator will not be allowed. These sketches never turn on Wi-Fi or Bluetooth, and
  the design has no camera. Please keep it that way.

## Credits

The screen driver is [CasioST75256](https://github.com/tkhoi0821-svg/Casio-classwiz-880BTG-lib) by GrayKazu
(tkhoi0821-svg), MIT licence. It is not copied here; install it separately. The ribbon pinout is also their work.
The sketches and documents were written with help from Claude (Anthropic).

Not connected to or endorsed by Casio. Names are used only to say which calculator this fits.
