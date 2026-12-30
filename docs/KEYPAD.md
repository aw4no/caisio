# Keypad

Found by wiring the pads to the ESP32 and pressing keys on one real unit (30 December 2026). RESET is held LOW, so the
calculator's own chip does not touch the keys.

| | KPI7 = IO42 | KPI6 = IO39 | KPI5 = IO40 | KPI4 = IO6 | KPI3 = IO5 |
|---|---|---|---|---|---|
| **KPO6 = IO44 (RX)** | SHIFT | VARIABLE | FUNCTION | DOWN | CATALOG |
| **KPO3 = IO17** | 7 | 8 | 9 | DEL | AC |
| **KPO2 = IO18** | 4 | 5 | 6 | x | / |
| **KPO1 = IO15** | 1 | 2 | 3 | + | - (expected, not confirmed) |
| **KPO0 = IO16** | 0 | . | x10^ | FORMAT | EXE |

![Wiring](keypad-wiring-map.png)

- `Keypad.h` in `sketches/ai_screen` reads these 25 keys. It has passed in simulation only so far.
- `key_finder` finds which two pins a key joins. `keypad_check` tests every wire, then maps all keys.
- KPO3 reads low by itself, probably because the calculator's chip pulls it down weakly. It is not a short: its keys work.

## How few wires?

These are on top of the screen, power and RESET wires. `Keypad.h` needs no change: keys without wires simply do nothing.

| Keys you get | Wires | Pads |
|---|---|---|
| 1 to 9 | **6** | KPI5, KPI6, KPI7 and KPO1, KPO2, KPO3 |
| 0 to 9, . and x10^ | **7** | the same, plus KPO0 |
| All of that, plus + - x /, DEL, AC, FORMAT and EXE | **9** | the same, plus KPI3 and KPI4 |
| Also SHIFT, VARIABLE, FUNCTION, DOWN and CATALOG | **10** | the same, plus KPO6 |

Seven wires are enough to turn pages in `ai_screen` (4, 5, 6 and 0). A calculator needs at least nine.
The counts come from the key map above. The smaller sets have not been tried on their own.

## Not working yet

- UP, LEFT, RIGHT, OK, SETTINGS, HOME, BACK, page up, page down, TOOLS. They are probably on KPI1 (IO2) and KPI2 (IO4):
  no key has ever shown up on those two wires, so check their joints first.
- The rows x to log and Ans to ). They are probably on KPO4 and KPO5, which have no label. PC13 is a guess for one of them.
- ON has not been mapped.
