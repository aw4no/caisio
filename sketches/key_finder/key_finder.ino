// Finds out how the calculator's keys are wired. Solder keypad pads to ANY of the pins in PINS, in any order.
// The screen names a key: hold it for a moment, then let go. BOOT button = skip this key.
// At the end it prints the key map in the Serial Monitor (115200), then shows every key you press.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Coin cells out.
#include <SPI.h>
#include <CasioST75256.h>
#include "driver/gpio.h"

// Free pins on this wiring. 7-14 run the screen; 0, 3, 45, 46 are boot pins; 26-37 are flash and PSRAM.
const int PINS[] = {1, 2, 4, 5, 6, 15, 16, 17, 18, 21, 39, 40, 41, 42, 44, 47, 48};   // 44 is the hole marked RX
const int N = sizeof PINS / sizeof PINS[0], GROUND = 99;
const char *const KEYS[] = {"UP", "DOWN", "LEFT", "RIGHT", "OK", "SETTINGS"};   // add more names here to map more keys
const int K = sizeof KEYS / sizeof KEYS[0];

struct Pair { int a, b; };                          // two pins that a key joins. b = GROUND: the key joins a to GND
Pair found[K]; bool same(Pair p, Pair q) { return p.a == q.a && p.b == q.b; }
const Pair NONE = {-1, -1}, MANY = {-2, -2};
bool stuck[N][N + 1];                               // already joined before any key was pressed

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);

void show(const char *a, const char *b, const char *c, const char *d) {
  const char *line[] = {a, b, c, d}; lcd.clear();
  for (int i = 0; i < 4; i++) { lcd.setCursor(4, 4 + 15 * i); lcd.print(line[i]); }
  lcd.display(true); lcd.display(true);             // sent twice, in case some data is lost
}

// Pulls each pin low in turn and looks for others that follow it. Pins are never driven high, so nothing can fight.
Pair scan(bool learn = false) {
  Pair hit = NONE; int hits = 0;
  auto join = [&](int i, int j) { if (learn) { stuck[i][j] = true; hits++; } else if (!stuck[i][j]) { hits++; hit = {PINS[i], j == N ? GROUND : PINS[j]}; } };
  for (int i = 0; i < N; i++) pinMode(PINS[i], INPUT_PULLUP);
  delayMicroseconds(200);
  bool low[N]; for (int i = 0; i < N; i++) { low[i] = digitalRead(PINS[i]) == LOW; if (low[i]) join(i, N); }
  for (int i = 0; i < N; i++) {
    if (low[i]) continue;
    digitalWrite(PINS[i], LOW); pinMode(PINS[i], OUTPUT_OPEN_DRAIN); digitalWrite(PINS[i], LOW); delayMicroseconds(100);
    for (int j = i + 1; j < N; j++) if (!low[j] && digitalRead(PINS[j]) == LOW) join(i, j);
    pinMode(PINS[i], INPUT_PULLUP); delayMicroseconds(200);
  }
  return hits == 0 ? NONE : hits == 1 || learn ? hit : MANY;
}
Pair steady() {                                     // the same answer 6 times in a row, about 60 ms
  Pair p = scan(); for (int i = 0; i < 5; i++) { delay(10); if (!same(scan(), p)) return MANY; } return p;
}
void name(char *out, size_t size, Pair p) { if (p.b == GROUND) snprintf(out, size, "IO%d + GND", p.a); else snprintf(out, size, "IO%d + IO%d", p.a, p.b); }
bool skipPressed() { if (digitalRead(0) == HIGH) return false; delay(30); while (digitalRead(0) == LOW) delay(10); return true; }

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // optional screen power wire
  pinMode(0, INPUT_PULLUP); Serial.begin(115200);
  delay(1500);
  lcd.begin(250000);
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);

  show("KEY FINDER", "Do not press any key.", "Checking the wires", "");
  delay(2500); scan(true);
  int touching = 0; char t[32] = "";
  for (int i = 0; i < N; i++) for (int j = i + 1; j <= N; j++) if (stuck[i][j]) {
    name(t, sizeof t, {PINS[i], j == N ? GROUND : PINS[j]}); Serial.printf("ALREADY JOINED: %s\n", t); touching++;
  }
  if (touching) { show("Joined with no key", t, "Check for solder", "touching. BOOT = go on"); while (!skipPressed()) delay(10); }

  char top[32], pins[32];
  for (int k = 0; k < K; k++) {
    snprintf(top, sizeof top, "Key %d of %d. Hold:", k + 1, K);
    show(top, KEYS[k], "", "BOOT = skip"); found[k] = NONE; bool warned = false;
    while (true) {
      if (skipPressed()) { Serial.printf("%s: skipped\n", KEYS[k]); break; }
      Pair p = steady();
      if (p.a >= 0) {
        int twin = -1; for (int i = 0; i < k; i++) if (same(found[i], p)) twin = i;
        name(pins, sizeof pins, p);
        if (twin >= 0) { snprintf(top, sizeof top, "That was %s", KEYS[twin]); show(top, "Now hold:", KEYS[k], "BOOT = skip"); while (!same(scan(), NONE)) delay(10); continue; }
        found[k] = p; Serial.printf("%s: %s\n", KEYS[k], pins);
        show(KEYS[k], pins, "Got it. Let go.", ""); while (!same(steady(), NONE)) delay(10);
        delay(300); break;
      }
      if (p.a == -2 && !warned && same(steady(), MANY) && same(steady(), MANY)) { warned = true; show("Several at once.", "Hold only:", KEYS[k], "BOOT = skip"); }
      delay(10);
    }
  }

  int got = 0; bool used[64] = {false};
  Serial.println("\n===== COPY FROM HERE =====");
  for (int k = 0; k < K; k++) if (found[k].a >= 0) { got++; used[found[k].a] = true; if (found[k].b < 64) used[found[k].b] = true; name(pins, sizeof pins, found[k]); Serial.printf("%s = %s\n", KEYS[k], pins); } else Serial.printf("%s = not found\n", KEYS[k]);
  Serial.print("Wires in use:"); for (int i = 0; i < 64; i++) if (used[i]) Serial.printf(" IO%d", i);
  Serial.println("\n===== TO HERE =====");
  snprintf(top, sizeof top, "Found %d of %d keys", got, K); show(top, "Now press any key", "to test it.", "");
}

void loop() {                                       // live test: shows the key you press
  static Pair last = NONE; Pair p = steady();
  if (same(p, last) || p.a == -2) return;
  last = p; if (p.a < 0) return;
  const char *which = "another key"; for (int k = 0; k < K; k++) if (same(found[k], p)) which = KEYS[k];
  char pins[32]; name(pins, sizeof pins, p); show("You pressed:", which, pins, ""); Serial.printf("Pressed %s (%s)\n", which, pins);
}
