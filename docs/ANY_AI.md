# Show any AI's answer on the calculator

ChatGPT, Gemini, Claude and others all write maths as Markdown with LaTeX. `sketches/ai_screen` reads that directly, so the
AI does not need to know anything about this screen.

1. Upload `sketches/ai_screen` once, then close the Arduino Serial Monitor.
2. Download `tools/send/index.html` and open it in Chrome or Edge on a computer.
3. Copy the answer with the AI's own **Copy** button, paste it, press **Send** and choose the USB port.

On the calculator: **2** = next, **8** = before, **1** = turn pages by itself on or off, **3** = last or first page, **7** = normal calculator (hold 7 there to come back; the answer is erased).

It wraps text, breaks long formulas at = or +, splits tall pages, and reports any symbol it could not draw. English and
Vietnamese work. For neater pages, first give the AI the short instructions in [PROMPT.txt](PROMPT.txt) (there is a button for it).

![Example](any-ai.png)

## For AI agents with a terminal

```
python3 tools/preview/preview.py sketches/ai_screen --text answer.md --times 3,12,21 -o out.png     look first
python3 tools/send/send.py answer.md COM5                                                          then show it
```

Both print `OK, N pages, everything drawn`, or name the last thing that could not be drawn. Fix that and send again.

Serial protocol, 115200 baud: byte 2, UTF-8 text (16000 bytes at most), byte 3. Byte 14 = next, 15 = back, 16 = stop or start turning.

## In your own sketch

Copy `MathPage.h`, `MathText.h` and `MathSymbols.h` next to it: `int pages = doc.open(text); doc.draw(0);`

## Limits

- Titles longer than about 26 characters are shortened. Tables are plain rows. Pictures and code blocks are not drawn as such.
- It shows what the AI wrote. It does not check whether the maths is right.
- The answer is kept in memory only, needs a USB cable to send, and is gone when the power is cut. Not for exams.
