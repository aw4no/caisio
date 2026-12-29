GRAPHING CALCULATOR BOARD, rev F: 67 x 100 mm, 48 keys at fx-880BTG positions (screen wired)
2 layers. Prototype: not yet built or tested.
The four graph keys (Y=, WINDOW, GRAPH, TRACE) are gone: put graphing on SHIFT combinations in firmware.

KEY POSITIONS
 Front photo of the fx-880BTG, corrected with your caliper readings:
 7 key 9.56, 7 to AC 64.77 outside, top row to bottom row 95.74, SETTINGS to rocker 63.99.
 Columns: 6-key rows 11.33 mm apart; number rows 13.80 mm apart.
 TEST BEFORE ORDERING: print paper-test-67x100.pdf at 100% and compare with the real calculator
 and, better, with the bare rubber pad.
 Printed 7-to-AC centre distance should be 55.20 mm.

PARTS
 1  ESP32-S3-WROOM-1-N16R8 MODULE (the bare metal-can module, not a dev board), soldered on the BACK
48  1N4148W SOD-123         2  100k 0805       1  10k 0805 (EN pull-up)     1  HT7333 SOT-89
 2  10uF 0805               1  100nF 0805      1  1uF 0805 (EN to GND)
 1  USB-C receptacle HRO TYPE-C-31-M-12 (16-pin), on the BACK, bottom edge
 2  5.1k 0805 (USB-C CC resistors)
 2  tact switch C&K KMR2 size 4.2 x 2.8 mm (BOOT, RESET), on the BACK
 1  TP4056 USB-C charger module WITH PROTECTION
 1  LiPo 503450 about 1000 mAh, with its own protection board
 1  switch, screws to suit your case bosses, rubber keypad with carbon pills

MOUNTING HOLES (copied from the fx-880BTG board, 10 positions)
 Pair  centre-to-centre width   distance from top edge
  1        41.5 mm                10.5 mm
  2        45.2 mm                32.1 mm
  3        45.2 mm                52.2 mm
  4        41.4 mm                87.2 mm
  5        41.4 mm                97.8 mm  (open notches in the bottom edge)
 Holes are 4.3 mm so the fx-style bosses pass through. Widths come from your readings and the bare-board
 photo. Heights are estimated: check them with page 1 of the paper test on the real board.

THICKNESS
 Board 1.6 mm + USB-C socket about 3.3 mm = about 4.9 mm, plus solder joints and wires.
 Battery (5 mm) and charger go in the case behind the screen, NOT behind this board.

LAYOUT AND WIRING
 LiPo -> charger B+ / B-          charger OUT+ / OUT- -> pads B+ / GND
 Switch -> pads SW, SW
 Screen pads: GND, 3V3, SCK(42), MOSI(41), CS(40), DC(39), RST(38)
 Key matrix now follows the physical layout:
 rows (top to bottom) GPIO 4,5,6,7,15,16,17,18,8; columns (left to right) GPIO 14,13,12,11,10,9.
 Order ENIG (gold) finish.

PROGRAMMING (USB-C port on the bottom edge)
 This port carries data only; it does not power or charge the calculator. Fit the battery, switch ON,
 then plug a data USB-C cable into the computer. Charging uses the TP4056 module's own port.
 Settings: ESP32S3 Dev Module, USB CDC On Boot Enabled, Flash 16MB, PSRAM OPI.
 If an upload fails: hold BOOT, tap RESET, release BOOT, upload again, then tap RESET.
 Leave holes in the case for the USB port and pinholes over BOOT and RESET.

CHECK AFTER SOLDERING THE USB SOCKET
 Its 4 metal shell tabs go through the board, two under the keypad beside EXP and FORMAT.
 Solder from the back and file anything that sticks out on the key side flat.

SAFETY
 Switch OFF while charging.
 Check battery polarity with a meter. TP4056 modules usually charge at 1 A: change the
 program resistor to 2.4k (about 0.5 A) unless the cell allows 1 A. Never solder onto the cell.
