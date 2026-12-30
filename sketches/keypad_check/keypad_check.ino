// Checks every keypad wire, then finds the keys. Upload, open Serial Monitor at 115200, and follow the text there.
// Wires: see keypad-wiring-map.png. Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Coin cells out.
#include <SPI.h>
#include <CasioST75256.h>
#include "driver/gpio.h"

struct Wire { int pin; const char *pad; };
const Wire W[] = {{2, "KPI1"}, {4, "KPI2"}, {5, "KPI3"}, {6, "KPI4"}, {40, "KPI5"}, {39, "KPI6"}, {42, "KPI7"},
                  {16, "KPO0"}, {15, "KPO1"}, {18, "KPO2"}, {17, "KPO3"}, {44, "KPO6"}, {47, "PC13"}};
const int N = sizeof W / sizeof W[0];
const char *const KEYS[] = {"UP", "DOWN", "LEFT", "RIGHT", "OK", "SETTINGS"};
const int K = sizeof KEYS / sizeof KEYS[0], RESET_PIN = 7, MAX_FOUND = 70;

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);
bool rest[N][N + 1];                          // joined with no key pressed. Column N = GND
int offState[N], onState[N], seen[N];         // seen: how many keys used this wire
struct Pair { int a, b; const char *key; } found[MAX_FOUND]; int foundCount = 0;
bool awake = false;

void show(const char *a, const char *b = "", const char *c = "", const char *d = "") {
  const char *line[] = {a, b, c, d}; lcd.clear();
  for (int i = 0; i < 4; i++) { lcd.setCursor(4, 4 + 15 * i); lcd.print(line[i]); }
  lcd.display(true); lcd.display(true);
}
void startScreen() {
  digitalWrite(RESET_PIN, LOW); pinMode(RESET_PIN, OUTPUT); digitalWrite(RESET_PIN, LOW); delay(200);   // calculator's chip off first
  lcd.begin(250000);
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
}
bool bootTapped() { if (digitalRead(0) == HIGH) return false; delay(30); while (digitalRead(0) == LOW) delay(10); delay(30); return true; }

// Charges the wire gently one way, lets go, and looks. A wire connected to nothing keeps its charge.
// 0 = nothing there, 1 = held high, 2 = held low, 3 = changing
int feel(int pin) {
  int hi = 0, lo = 0; const int T = 40;
  for (int i = 0; i < T; i++) {
    pinMode(pin, INPUT_PULLDOWN); delayMicroseconds(300); pinMode(pin, INPUT); delayMicroseconds(300); if (digitalRead(pin)) hi++;
    pinMode(pin, INPUT_PULLUP); delayMicroseconds(300); pinMode(pin, INPUT); delayMicroseconds(300); if (!digitalRead(pin)) lo++;
    delay(2);
  }
  if (hi < T / 8 && lo < T / 8) return 0;
  return hi > T * 3 / 4 ? 1 : lo > T * 3 / 4 ? 2 : 3;
}
const char *STATE[] = {"nothing", "high", "low", "changing"};

// level LOW: all pins pulled up, one pulled low at a time. level HIGH: the other way round. Finds pins that follow.
void sweep(int level, bool hit[N][N + 1]) {
  int pull = level == LOW ? INPUT_PULLUP : INPUT_PULLDOWN; bool at[N];
  for (int i = 0; i < N; i++) pinMode(W[i].pin, pull);
  delayMicroseconds(300);
  for (int i = 0; i < N; i++) { at[i] = digitalRead(W[i].pin) == level; if (at[i] && level == LOW) hit[i][N] = true; }
  for (int i = 0; i < N; i++) {
    if (at[i] || (level == HIGH && offState[i] == 2)) continue;   // never push HIGH into a wire that is held low
    digitalWrite(W[i].pin, level); gpio_set_drive_capability((gpio_num_t)W[i].pin, GPIO_DRIVE_CAP_0);
    pinMode(W[i].pin, OUTPUT); digitalWrite(W[i].pin, level); delayMicroseconds(150);
    for (int j = 0; j < N; j++) if (j != i && !at[j] && digitalRead(W[j].pin) == level) hit[min(i, j)][max(i, j)] = true;
    pinMode(W[i].pin, pull); delayMicroseconds(300);
  }
  for (int i = 0; i < N; i++) pinMode(W[i].pin, INPUT);
}
// Returns how many new joins there are. If exactly one, a and b tell which.
int look(int &a, int &b) {
  static bool hit[N][N + 1]; memset(hit, 0, sizeof hit); sweep(LOW, hit); sweep(HIGH, hit);
  int n = 0, ground = -1, grounds = 0;
  for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) if (hit[i][j] && !rest[i][j]) { n++; a = i; b = j; }
  for (int i = 0; i < N; i++) if (hit[i][N] && !rest[i][N]) { ground = i; grounds++; }
  if (n || !grounds) return n;
  if (grounds > 1) return 2;
  int low = -1, lows = 0; for (int i = 0; i < N; i++) if (rest[i][N]) { low = i; lows++; }
  a = ground; b = lows == 1 ? low : N; if (a > b) { int t = a; a = b; b = t; }     // it met the wire that is always low
  return 1;
}
int steady(int &a, int &b) {
  int n = look(a, b); for (int i = 0; i < 3; i++) { int c = a, d = b; delay(8); int m = look(c, d); if (m != n || (n == 1 && (c != a || d != b))) return 2; } return n;
}
void letGo() { int a = 0, b = 0; while (steady(a, b)) delay(10); delay(150); }
void label(char *out, size_t size, int a, int b) { snprintf(out, size, "%s + %s", W[a].pad, b == N ? "GND" : W[b].pad); }

void report() {
  Serial.println("\n===== COPY FROM HERE =====");
  Serial.printf("calculator ran: %s\n", awake ? "yes" : "NO");
  for (int i = 0; i < N; i++) {
    const char *verdict = seen[i] ? "GOOD" : rest[i][N] ? "ALWAYS LOW" : offState[i] || onState[i] ? "connected, no key yet" : awake ? "NOT CONNECTED?" : "unknown";
    Serial.printf("%s IO%d: off=%s on=%s", W[i].pad, W[i].pin, STATE[offState[i]], STATE[onState[i]]);
    if (rest[i][N] && W[i].pin <= 20) { pinMode(W[i].pin, INPUT_PULLUP); delay(5); Serial.printf(" %dmV", (int)analogReadMilliVolts(W[i].pin)); pinMode(W[i].pin, INPUT); }
    Serial.printf(" keys=%d -> %s\n", seen[i], verdict);
  }
  for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) if (rest[i][j]) Serial.printf("TOUCHING: %s and %s\n", W[i].pad, W[j].pad);
  char t[32]; for (int i = 0; i < foundCount; i++) { label(t, sizeof t, found[i].a, found[i].b); Serial.printf("%s = %s\n", found[i].key, t); }
  Serial.println("===== TO HERE =====\n");
}

void setup() {
  digitalWrite(RESET_PIN, LOW); pinMode(RESET_PIN, OUTPUT); digitalWrite(RESET_PIN, LOW);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  pinMode(0, INPUT_PULLUP); Serial.begin(115200); delay(1500);
  startScreen();
  show("KEYPAD CHECK", "Open Serial Monitor.", "Then tap BOOT.", "Touch no keys.");
  uint32_t lastSay = 0; while (!bootTapped()) { if (millis() - lastSay > 3000) { lastSay = millis(); Serial.println("Ready. Touch no keys and tap BOOT."); } delay(5); }

  // 1. wires with the calculator's chip held off
  for (int i = 0; i < N; i++) offState[i] = feel(W[i].pin);
  static bool hit[N][N + 1]; sweep(LOW, hit); sweep(HIGH, hit); memcpy(rest, hit, sizeof rest);

  // 2. wires with the calculator running normally: a good wire then shows the chip's signals
  show("Step 2. The Casio", "starts now.", "Press its ON key", "and wait 15 seconds.");
  Serial.println("Step 2: press the calculator's ON key now, then touch nothing for 15 seconds.");
  delay(2500);
  lcdSpi.end(); for (int p : {8, 9, 10, 11, 12}) pinMode(p, INPUT);        // let go of the screen before the other chip wakes
  pinMode(RESET_PIN, INPUT);
  int edges = 0, was = digitalRead(12); uint32_t t0 = millis();
  while (millis() - t0 < 12000) { for (int i = 0; i < 2000; i++) { int c = digitalRead(12); if (c != was) { edges++; was = c; } } delay(1); }
  awake = edges > 50;
  for (int i = 0; i < N; i++) onState[i] = feel(W[i].pin);

  // 3. keys
  startScreen(); delay(100);
  char top[32], t[32]; int a = 0, b = 0;
  letGo();
  for (int k = 0; k < K; k++) {
    snprintf(top, sizeof top, "Key %d of %d. Hold:", k + 1, K); show(top, KEYS[k], "", "BOOT = skip");
    while (true) {
      if (bootTapped()) { Serial.printf("%s: skipped\n", KEYS[k]); break; }
      if (steady(a, b) != 1) { delay(5); continue; }
      const char *twin = nullptr; for (int i = 0; i < foundCount; i++) if (found[i].a == a && found[i].b == b) twin = found[i].key;
      if (twin) { snprintf(top, sizeof top, "That was %s", twin); show(top, "Now hold:", KEYS[k], "BOOT = skip"); letGo(); continue; }
      found[foundCount++] = {a, b, KEYS[k]}; seen[a]++; if (b < N) seen[b]++;
      label(t, sizeof t, a, b); Serial.printf("%s: %s\n", KEYS[k], t); show(KEYS[k], t, "Got it. Let go."); letGo(); break;
    }
  }
  show("Now press EVERY", "other key, one by one.", "Tap BOOT when done.");
  Serial.println("Now press every other key, one at a time. Tap BOOT when done.");
  while (!bootTapped()) {
    if (steady(a, b) != 1) { delay(5); continue; }
    bool old = false; for (int i = 0; i < foundCount; i++) if (found[i].a == a && found[i].b == b) old = true;
    label(t, sizeof t, a, b);
    if (!old && foundCount < MAX_FOUND) { found[foundCount++] = {a, b, "other"}; seen[a]++; if (b < N) seen[b]++; }
    snprintf(top, sizeof top, "%d keys found", foundCount); show(top, t, "Next key.", "BOOT = done"); letGo();
  }
  report(); show("Done.", "Copy the text from", "Serial Monitor.", "BOOT = print again");
}
void loop() { if (bootTapped()) report(); delay(10); }
