# Troubleshooting

## Blank screen

1. **Run `wiring_check` first.** Our blank screen was simply RSTB and CSB not conducting.
2. **Check the calculator by itself.** With 3V3 and GND connected and RESET not held low, press ON. If its normal picture
   appears, the board and screen are alive. `screen_hello` holds RESET low, so the calculator ignores its keys while it runs.
   That is normal.
3. **Suspect enamelled wire.** Scrape it bright and coat it with solder, or use plastic-insulated wire.
4. **"Sent" messages prove nothing.** The screen never answers, so the ESP32 cannot tell whether it received anything.

## Bits of the previous page stay on the screen

Some data was lost on the wires. Changing 1 MHz to 250 kHz, using the weakest pin drive and resending the whole picture
once a second gave a clean screen on our unit. All the sketches now do this. If it comes back, shorten the wires, CLK and GND first.

## `HEX` error when compiling CasioST75256 1.8.0

`CasioST75256.cpp` has a variable called `HEX`, which Arduino already defines. Add this line just above
`static const char HEX[]` (about line 1198):

```cpp
#undef HEX
```

## `expected identifier before numeric constant`

A name in the code is one that Arduino already uses, such as `BIN` or `HEX`. Early copies of `MathText.h` had this mistake, so
download the current ones. The preview tool now catches most of these.

## The screen does not come back after swapping modes a few times

Seen with a sketch that set IO13 and IO14 LOW on every swap to "power-cycle" the screen. That pad is joined to 3V3, so it is
a short circuit (the likely cause, not measured). Unplug USB once, then use the current `CasioMode.h`: it leaves those pins
HIGH and comes back by restarting the ESP32. `ai_screen` also restarts when BOOT is held for 2 seconds.

## Upload problems

- **No port:** choose it again in Tools > Port. Every newly opened sketch forgets it.
- **Still no port, or "Invalid head of packet":** hold BOOT, tap RST, release BOOT, then upload.

## Using the ESP32 as a voltmeter

- About 3160 mV is the most `analogReadMilliVolts()` can really measure here.
- 3.3 V may show as about 3173 or as **5004 mV**. Both just mean "at the limit", not 5 V.
- A slowly drifting 200 to 600 mV means the pin is connected to nothing.
- Never touch the 5 V VIN pin with a test wire.

## Ideas that turned out wrong

- "The screen needs different startup commands." They matched the library.
- "The main chip switches the screen's power through R8." The screen stayed powered with the chip in reset.
- "The board was getting 5 V." It was 3.3 V.
- "GND was missing." It was connected.
