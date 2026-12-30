// MY CALCULATOR. Change the three parts below, or ask any AI to (give it AI_PROMPT.txt).
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Coin cells out.
#include "Easy.h"

int page = 0; const int PAGES = 3;      // which screen is showing
int line = 0; const int LINES = 6;      // which line is chosen
float zoom = 1;

// ---------- 1. WHAT EACH KEY DOES ----------
extern const char HOLD_KEYS[] = "09";   // keys that also do something when held. Their tap counts when you let go
extern const char RETURN_KEY = '9';     // hold this in the normal calculator to come back (1 to 9)

void onKey(char k) {                    // a tap. Other keys repeat while held
  switch (k) {
    case '8': if (page == 2) zoom *= 1.25f; else line = max(0, line - 1); break;             // up
    case '2': if (page == 2) zoom /= 1.25f; else line = min(LINES - 1, line + 1); break;     // down
    case '4': page = (page + PAGES - 1) % PAGES; break;                                      // left: page before
    case '6': page = (page + 1) % PAGES; break;                                              // right: next page
  }
  redraw();
}

void onHold(char k) {                   // held for about a second
  if (k == '9') swapToCasio();          // the normal calculator. Hold 9 there to come back
  if (k == '0') { page = 0; line = 0; zoom = 1; redraw(); }
}

// ---------- 2. WHAT THE SCREEN SHOWS ----------
void drawScreen() {
  if (page == 0) {                      // a list to move through
    static const char *const ITEM[LINES] = {"Mechanics", "Electricity", "Calculus", "Statistics", "Waves", "Heat"};
    m.title("Topics", 1, PAGES);
    int first = constrain(line - 1, 0, LINES - 4);
    for (int i = 0; i < 4; i++) {
      int y = 14 + 13 * i, n = first + i; bool chosen = n == line;
      if (chosen) lcd.fillRect(0, y - 3, 192, 13, 3);
      m.text(6, y, ITEM[n], chosen ? 0 : 3);
    }
  } else if (page == 1) {               // maths
    m.title("Maths", 2, PAGES);
    m.mathCentered(37, R"(x = \frac{-b \pm \sqrt{b^2-4ac}}{2a})");
  } else {                              // a graph
    m.title("y = sin x", 3, PAGES);
    lcd.drawFastHLine(0, 37, 192, 1); lcd.drawFastVLine(96, 11, 52, 1);
    int before = 0;
    for (int x = 0; x < 192; x++) {
      int y = 37 - lroundf(20 * sinf((x - 96) / (15.0f * zoom)));
      if (x) lcd.drawLine(x - 1, before, x, y, 3); before = y;
    }
  }
}
