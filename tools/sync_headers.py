#!/usr/bin/env python3
"""Arduino needs every header beside its sketch, so some files exist several times. Edit the first copy, then run this."""
import pathlib, shutil
S = pathlib.Path(__file__).resolve().parents[1] / "sketches"
COPIES = {"screen_template/MathText.h": ["esp32_features", "maths_symbols", "ai_screen", "calc_os", "my_calculator"],
          "screen_template/MathSymbols.h": ["esp32_features", "maths_symbols", "ai_screen", "calc_os", "my_calculator"],
          "ai_screen/MathPage.h": ["calc_os"], "ai_screen/CasioMode.h": ["calc_os", "my_calculator"],
          "calc_os/Keys.h": ["my_calculator", "ai_screen"]}
for source, targets in COPIES.items():
    for t in targets: shutil.copy(S / source, S / t)
print("Copied", ", ".join(COPIES))
