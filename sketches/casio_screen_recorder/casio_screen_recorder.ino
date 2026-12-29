// Version 2: record and replay.
// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.
// Records the signals the Casio sends to its screen, switches the Casio chip off,
// then plays exactly the same signals back from the ESP32.
#include "driver/dedic_gpio.h"
#include "driver/gpio.h"
#include "hal/dedic_gpio_cpu_ll.h"
#include "hal/wdt_hal.h"
#include "soc/timer_group_struct.h"

const int PINS[5] = {8, 9, 10, 11, 12};   // RSTB, A0, CS, SDA, CLK = bit 0..4 of a sample
const int CASIO_RESET = 7;
const uint32_t GAP = 12000;               // 50 us in CPU cycles; longer pauses are stored as 0x80 | n
uint8_t *buf; size_t cap = 0, n = 0;

static size_t record(uint8_t *b, size_t size, uint32_t maxCycles);
static void replay(const uint8_t *b, size_t count);
static void report(const uint8_t *b, size_t count);
static void line(const char *s);

static size_t IRAM_ATTR __attribute__((noinline, optimize("O2"))) record(uint8_t *b, size_t size, uint32_t maxCycles) {
  size_t i = 0;
  portDISABLE_INTERRUPTS();
  uint32_t t0 = esp_cpu_get_cycle_count(), tl = t0;
  uint32_t last = dedic_gpio_cpu_ll_read_in();
  b[i++] = last;
  while (i + 2 < size) {
    uint32_t v = dedic_gpio_cpu_ll_read_in();
    uint32_t t = esp_cpu_get_cycle_count();
    if (v != last) {
      b[i++] = v; last = v;
      uint32_t d = t - tl; tl = t;
      if (d > GAP) { b[i - 1] = 0x80 | (31 - __builtin_clz(d / GAP)); b[i++] = v; }
    } else if (t - t0 > maxCycles) break;
  }
  portENABLE_INTERRUPTS();
  return i;
}

static uint32_t gapMicros(uint8_t m) { return 50UL << (m & 31); }

static void replay(const uint8_t *b, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (b[i] & 0x80) {
      uint32_t us = gapMicros(b[i]) * 2;             // never shorter than the original pause
      if (us > 100000) us = 100000;
      if (us >= 2000) delay(us / 1000); else delayMicroseconds(us);
      continue;
    }
    for (int p = 0; p < 5; p++) if (p != 4) gpio_set_level((gpio_num_t)PINS[p], b[i] >> p & 1);
    gpio_set_level((gpio_num_t)PINS[4], b[i] >> 4 & 1);   // clock last
    delayMicroseconds(1);
  }
}

static void line(const char *s) { Serial.println(s); Serial.flush(); delay(4); }

static void report(const uint8_t *b, size_t count) {
  char out[160], tmp[24]; int len = 0; out[0] = 0;
  int bits = 0, val = 0, runVal = -1, runLen = 0; long frames = 0, bad = 0; int lines = 0;
  auto endLine = [&]() { if (len && lines < 400) { line(out); lines++; } len = 0; out[0] = 0; };
  auto add = [&](const char *t) { int l = strlen(t); if (len + l > 100) { endLine(); len = snprintf(out, sizeof out, "   "); } memcpy(out + len, t, l + 1); len += l; };
  auto flush = [&]() {
    if (!runLen) return;
    if (runVal < 256) for (int k = 0; k < runLen; k++) { endLine(); snprintf(tmp, sizeof tmp, "%02X:", runVal); add(tmp); }
    else { if (runLen > 1) snprintf(tmp, sizeof tmp, " %02Xx%d", runVal & 255, runLen); else snprintf(tmp, sizeof tmp, " %02X", runVal & 255); add(tmp); }
    runLen = 0;
  };
  uint8_t prev = b[0];
  for (size_t i = 1; i < count; i++) {
    uint8_t v = b[i];
    if (v & 0x80) {
      uint32_t us = gapMicros(v);
      if (us >= 1000) { flush(); snprintf(tmp, sizeof tmp, " ~%lums", (unsigned long)(us / 1000)); add(tmp); }
      continue;
    }
    uint8_t x = v ^ prev; prev = v;
    if (x & 1) { flush(); endLine(); line(v & 1 ? "[RST high]" : "[RST low]"); }
    if (x & 4) { if (v & 4) { frames++; if (bits) bad++; } bits = 0; val = 0; }
    if ((x & 16) && (v & 16) && !(v & 4)) {
      val = val << 1 | (v >> 3 & 1);
      if (++bits == 8) {
        int t = val | (v >> 1 & 1) << 8;
        if (t != runVal) { flush(); runVal = t; }
        runLen++; bits = 0; val = 0;
      }
    }
  }
  flush(); endLine();
  snprintf(out, sizeof out, "frames %ld, incomplete %ld, samples %u", frames, bad, (unsigned)count); line(out);
}

void setup() {
  Serial.begin(115200);
  delay(3000);
  for (int p : PINS) pinMode(p, INPUT);

  wdt_hal_context_t h = {};               // recording takes longer than the interrupt watchdog allows
  h.inst = WDT_MWDT1; h.mwdt_dev = &TIMERG1;
  wdt_hal_write_protect_disable(&h); wdt_hal_disable(&h); wdt_hal_write_protect_enable(&h);

  dedic_gpio_bundle_config_t c = {};
  c.gpio_array = PINS; c.array_size = 5; c.flags.in_en = 1;
  dedic_gpio_bundle_handle_t bundle;
  ESP_ERROR_CHECK(dedic_gpio_new_bundle(&c, &bundle));

  cap = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  cap = cap > 30000 ? cap - 20000 : 0;
  if (cap > 220000) cap = 220000;
  buf = (uint8_t *)heap_caps_malloc(cap, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf) { line("no memory"); while (true) delay(1000); }

  while (n < 1500) {
    pinMode(CASIO_RESET, OUTPUT); digitalWrite(CASIO_RESET, LOW);
    line("GET READY..."); delay(2000);
    line("PRESS ON ONCE, then hands off (10 seconds)"); delay(50);
    pinMode(CASIO_RESET, INPUT);
    n = record(buf, cap, 2400000000u);
    if (n < 1500) line("Too little recorded. Trying again.");
  }

  // switch the Casio chip off, take the wires, and blank the screen on purpose
  digitalWrite(CASIO_RESET, LOW); pinMode(CASIO_RESET, OUTPUT); digitalWrite(CASIO_RESET, LOW);
  for (int p : PINS) { pinMode(p, OUTPUT); digitalWrite(p, p == 10 ? HIGH : LOW); }
  delay(100);
  line("CASIO CHIP IS OFF. Screen should be blank now.");
  delay(3000);
  for (int k = 1; k <= 3; k++) {
    Serial.printf("REPLAY %d: does the Casio picture come back?\n", k);
    replay(buf, n);
    delay(5000);
  }
  line("===== COPY FROM HERE =====");
  report(buf, n);
  line("===== TO HERE =====");
}

void loop() { delay(1000); }
