# Hardware notes

From one unit, board `NEW SCI-2401,VER:05`, `24/Jan-2024`. "Measured" means we saw it on that unit.

## Main parts

- Main chip: 48-pin LQFP, no readable marking, not identified.
- 8-pin flash chip beside it, on its own pads (QSPISCK, QSPIWP, MOSI, MISO, PICS). Those are **not** the screen's pads.
- Screen: 192 x 63 dots, 4 greys, plus a row of icons, on a 13-contact ribbon.
- Supply: originally two CR2025 cells. It runs normally from 3.3 V on the VCC pad. **Measured.**
- R1 is marked 01C (10 kilohm) and appears to pull RESET up to VCC. *Read from photos.*

## Screen signals

- SPI mode 0. A0 low means command, high means data.
- Use **250 kHz with the weakest pin drive**. At 1 MHz with long wires, some data was lost and bits of the last page stayed on.
- With the calculator on and idle: RSTB=1, A0=1, CSB=0, SDA=0, CLK=0. **Measured.**
- With RESET held low, all five screen signals are released, so the ESP32 can drive them. **Measured.**
- Start of the recorded startup commands, which match the library: `E3, E1, 30, 94, AE, 20 0B, 81 3B 01, 31`. **Measured.**

The controller behaves like an ST75256. Nobody has confirmed the chip's identity.

## Ribbon (from the library author, not checked by us)

Contacts counted left to right with the screen at the top:

| Contact | Use |
|---|---|
| 1 | Capacitor to GND |
| 2-3 | Capacitor between them |
| 4-5 | Capacitor between them |
| 6 | Screen power, 3 V to 4.8 V maximum |
| 7, 8 | GND |
| 9 | CSB |
| 10 | A0 |
| 11 | RSTB |
| 12 | CLK |
| 13 | SDA |

Source: https://github.com/tkhoi0821-svg/Casio-classwiz-880BTG-lib/issues/1

If you use the bare screen on another board, include those capacitors. We did not measure their values.

## The two VCC pads

- **Near R1 and RESET:** connect 3V3 here.
- **Just below the ribbon:** feeds the screen. It read as powered even with the main chip held in reset.

Our working unit also has a wire from IO13/IO14 to the ribbon pad, and the sketches set those pins HIGH. It is probably
not needed, but we have not tested without it. **Never set IO13 or IO14 LOW:** the pad is already fed from 3V3, so that is a
short circuit through the ESP32's pins. It cannot power-cycle the screen. If the screen stays blank and `wiring_check` passes, try adding it.

## Keypad pads (key map: [KEYPAD.md](KEYPAD.md))

Pads marked KPI1 to KPI7 and KPO0, KPO1, KPO2, KPO3 and KPO6 are visible on the back. **KPO4 and KPO5 have not been
located.** The names suggest inputs and outputs of a key matrix.

## ESP32 board used

`ESP32-S3_MINI_Nano`, sold as N16R8 (8 MB PSRAM confirmed). Each row on the back has two labels for two holes, so it is
easy to pick the wrong hole of a pair. `wiring_check` catches that. The VIN row carries 5 V: keep it away from the calculator.
