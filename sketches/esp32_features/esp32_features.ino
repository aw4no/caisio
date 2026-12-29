// ESP32-S3 features that are useful in a calculator, shown on its screen. No Wi-Fi or Bluetooth.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. For PSRAM set PSRAM: OPI PSRAM (N16R8 boards).
// Pages change by themselves. BOOT button = next page.
#include <SPI.h>
#include <CasioST75256.h>
#include "driver/gpio.h"
#include <Preferences.h>
#include "MathText.h"

SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
MathText m(lcd);
Preferences saved;                              // small storage in flash that survives power off
uint32_t starts = 0;
const int COUNT = 6;

// ---------- two cores ----------
struct Job { int from, to; float result; volatile bool done; };
float work(int from, int to) {                  // part of the integral of sin(x)^2 from 0 to pi, 200000 slices
  float s = 0; const float h = 3.14159265f / 200000;
  for (int i = from; i < to; i++) { float y = sinf((i + 0.5f) * h); s += y * y * h; }
  return s;
}
void worker(void *p) { Job *j = (Job *)p; j->result = work(j->from, j->to); j->done = true; vTaskDelete(NULL); }
uint32_t oneCore = 0, twoCores = 0; float answer = 0;
void measureCores() {
  uint32_t t = micros(); answer = work(0, 200000); oneCore = micros() - t;
  static Job j; j.from = 0; j.to = 100000; j.result = 0; j.done = false;
  t = micros();
  if (xTaskCreatePinnedToCore(worker, "maths", 4096, &j, 1, NULL, 0) != pdPASS) return;   // core 0; loop() runs on core 1
  float b = work(100000, 200000);
  while (!j.done) delay(1);
  twoCores = micros() - t; answer = j.result + b;
}

// ---------- pages ----------
void pageChip() {
  m.title("The chip", 1, COUNT);
  m.textf(4, 14, "%s", ESP.getChipModel());
  m.textf(4, 27, "%d cores at %lu MHz", (int)ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  m.textf(4, 40, "Flash set to %lu MB", (unsigned long)(ESP.getFlashChipSize() >> 20));
  m.textf(4, 53, "On for %lu s", (unsigned long)(millis() / 1000));
}
void bar(int y, const char *name, uint32_t used, uint32_t total) {
  m.text(4, y, name);
  if (!total) { m.text(52, y, "off"); return; }
  lcd.drawRect(52, y, 80, 8); lcd.fillRect(53, y + 1, (uint32_t)(78.0f * used / total), 6, 2);
  m.textf(137, y, "%lu KB", (unsigned long)(total >> 10));
}
void pageMemory() {
  m.title("Memory in use", 2, COUNT);
  bar(17, "RAM", ESP.getHeapSize() - ESP.getFreeHeap(), ESP.getHeapSize());
  bar(33, "PSRAM", ESP.getPsramSize() - ESP.getFreePsram(), ESP.getPsramSize());
  m.text(4, 51, "PSRAM: turn on in Tools menu");
}
void pageSaved() {
  m.title("Saved in flash", 3, COUNT);
  m.textf(4, 18, "Started %lu times", (unsigned long)starts);
  m.text(4, 34, "Still counts after power off.");
  m.text(4, 50, "Use for Ans, memory, Y= list");
}
void pageCores() {
  m.title("Two cores", 4, COUNT);
  m.textf(4, 15, "1 core:  %.1f ms", oneCore / 1000.0f);
  m.textf(4, 28, "2 cores: %.1f ms", twoCores / 1000.0f);
  if (twoCores) m.textf(130, 28, "x%.2f", (float)oneCore / twoCores);
  int x = m.integral(6, 41, 18, "0", "π"); m.textf(x, 47, "sin^2x dx = %.4f", answer);
}
void pageTemperature() {
  static float now = 0; static uint32_t last = 0;
  if (!last || millis() - last > 1000) { now = temperatureRead(); last = millis(); }
  m.title("Chip temperature", 5, COUNT);
  m.textf(4, 20, "%.1f °C", now);
  m.text(4, 36, "Inside the chip, so warmer");
  m.text(4, 48, "than the room.");
}
void pageContrast(float t) {
  int v = 113 + (int)(10 + 10 * sinf(t * 0.9f));                    // 113..133, the normal value is 123
  lcd.setVop(v);
  m.title("Contrast and greys", 6, COUNT);
  m.textf(4, 15, "setVop(%d)", v);
  for (int i = 0; i < 4; i++) { lcd.fillRect(4 + i * 46, 28, 42, 20, i); lcd.drawRect(4 + i * 46, 28, 42, 20); m.textf(22 + i * 46, 52, "%d", i); }
}

int page = 0; uint32_t started = 0; bool wasDown = false;
// Sends the picture. The screen cannot report lost data, so a new page is sent whole twice, then again every second.
void show(int page) {
  static int last = -1, repeats = 0; static uint32_t lastFull = 0;
  if (page != last) { last = page; repeats = 2; }
  bool full = repeats > 0 || millis() - lastFull > 1000;
  if (full) { lastFull = millis(); if (repeats) repeats--; }
  lcd.display(full);
}

void setup() {
  digitalWrite(7, LOW); pinMode(7, OUTPUT); digitalWrite(7, LOW);        // calculator's own chip off, always first
  delay(200);
  for (int p : {13, 14}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // optional screen power wire
  pinMode(0, INPUT_PULLUP);
  delay(200);
  lcd.begin(250000);                                                     // slow, gentle signals suit long wires
  for (int p : {8, 9, 10, 11, 12}) gpio_set_drive_capability((gpio_num_t)p, GPIO_DRIVE_CAP_0);
  saved.begin("calc", false);
  starts = saved.getUInt("starts", 0) + 1; saved.putUInt("starts", starts);
  measureCores();
  started = millis();
}
void loop() {
  bool down = digitalRead(0) == LOW;
  if ((down && !wasDown) || millis() - started > 7000) {
    if (page == 5) lcd.setVop(123);
    page = (page + 1) % COUNT; started = millis();
  }
  wasDown = down;
  lcd.clear();
  switch (page) {
    case 0: pageChip(); break;
    case 1: pageMemory(); break;
    case 2: pageSaved(); break;
    case 3: pageCores(); break;
    case 4: pageTemperature(); break;
    case 5: pageContrast((millis() - started) / 1000.0f); break;
  }
  show(page);
  delay(30);
}
