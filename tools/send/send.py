#!/usr/bin/env python3
"""Shows an AI answer (Markdown with LaTeX) on the calculator running sketches/ai_screen. For AI agents and terminals.

  pip install pyserial
  python3 tools/send/send.py answer.md [COM5]        use - instead of a file name to read standard input
"""
import sys, time, unicodedata
import serial, serial.tools.list_ports
if len(sys.argv) < 2: sys.exit(__doc__)
text = sys.stdin.read() if sys.argv[1] == "-" else open(sys.argv[1], encoding="utf-8").read()
data = unicodedata.normalize("NFC", "".join(c for c in text if c >= " " or c in "\n\t")).encode()
if len(data) > 16000: sys.exit("Too long: 16000 bytes at most. Send it in parts.")
ports = [sys.argv[2]] if len(sys.argv) > 2 else [p.device for p in serial.tools.list_ports.comports() if p.vid == 0x303A]
if not ports: sys.exit("No ESP32 found. Give the port, for example COM5.")
with serial.Serial(ports[0], 115200, timeout=0.2, write_timeout=5) as s:
    time.sleep(1.5); s.reset_input_buffer()
    data = b"\x02" + data + b"\x03"
    for i in range(0, len(data), 256): s.write(data[i:i + 256]); time.sleep(0.015)
    end = time.time() + 8; ok = False
    while time.time() < end and not ok:
        line = s.readline().decode(errors="replace").strip()
        if line: print(line); ok = line.startswith("OK")
sys.exit(0 if ok else "No answer. Is sketches/ai_screen uploaded, and the Serial Monitor closed?")
