// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.
// Checks all six signal wires: loose, swapped, or touching. If all are right it shows Hello.
#include <SPI.h>
#include <CasioST75256.h>
#include "driver/dedic_gpio.h"
#include "driver/gpio.h"
#include "hal/dedic_gpio_cpu_ll.h"
#include "hal/wdt_hal.h"
#include "soc/timer_group_struct.h"

const int RESET_PIN = 7;
const int PIN[5] = {8, 9, 10, 11, 12};
const char *NAME[5] = {"RSTB", "A0", "CSB", "SDA", "CLK"};
SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
uint32_t edges[5];
int problems = 0;

static void countEdges(uint32_t *e, uint32_t cycles);

static void IRAM_ATTR __attribute__((noinline, optimize("O2"))) countEdges(uint32_t *e, uint32_t cycles) {
  uint32_t a = 0, b = 0, c = 0, d = 0, f = 0;
  portDISABLE_INTERRUPTS();
  uint32_t t0 = esp_cpu_get_cycle_count(), last = dedic_gpio_cpu_ll_read_in();
  while (true) {
    uint32_t v = dedic_gpio_cpu_ll_read_in(), x = v ^ last;
    if (x) { last = v; a += x & 1; b += x >> 1 & 1; c += x >> 2 & 1; d += x >> 3 & 1; f += x >> 4 & 1; }
    else if (esp_cpu_get_cycle_count() - t0 > cycles) break;
  }
  portENABLE_INTERRUPTS();
  e[0] = a; e[1] = b; e[2] = c; e[3] = d; e[4] = f;
}

int volts(int pin, gpio_pull_mode_t pull) {
  analogReadMilliVolts(pin);
  gpio_set_pull_mode((gpio_num_t)pin, pull);
  delay(5);
  return analogReadMilliVolts(pin);
}
int pulledDifference(int pin) {                 // about 0 = something drives the wire, large = nothing does
  int worst = 0;
  for (int k = 0; k < 10; k++) worst = max(worst, abs(volts(pin, GPIO_PULLUP_ONLY) - volts(pin, GPIO_PULLDOWN_ONLY)));
  return worst;
}
void fail(const char *text) { problems++; Serial.print("  PROBLEM: "); Serial.println(text); }

void setup() {
  char s[100];
  Serial.begin(115200);
  pinMode(RESET_PIN, OUTPUT); digitalWrite(RESET_PIN, LOW);
  delay(3000);

  Serial.println("1. Looking for wires that touch each other");
  int busy = 0;                                 // with the Casio off, nothing should drive the wires
  for (int p : PIN) if (pulledDifference(p) < 1500) busy++;
  bool resetWorks = busy < 3;
  if (!resetWorks) fail("IO7 does not switch the Casio off. RESET is loose, or swapped with RSTB");
  for (int i = 0; i < 5 && resetWorks; i++) {
    for (int p : PIN) pinMode(p, INPUT_PULLUP);
    delay(10);
    if (!digitalRead(PIN[i])) { snprintf(s, sizeof s, "%s touches GND or another wire", NAME[i]); fail(s); continue; }
    pinMode(PIN[i], OUTPUT); digitalWrite(PIN[i], LOW); delay(5);
    for (int j = i + 1; j < 5; j++) if (!digitalRead(PIN[j])) { snprintf(s, sizeof s, "%s and %s touch", NAME[i], NAME[j]); fail(s); }
  }
  for (int p : PIN) pinMode(p, INPUT);

  wdt_hal_context_t h = {};
  h.inst = WDT_MWDT1; h.mwdt_dev = &TIMERG1;
  wdt_hal_write_protect_disable(&h); wdt_hal_disable(&h); wdt_hal_write_protect_enable(&h);
  dedic_gpio_bundle_config_t c = {};
  c.gpio_array = PIN; c.array_size = 5; c.flags.in_en = 1;
  dedic_gpio_bundle_handle_t bundle;
  ESP_ERROR_CHECK(dedic_gpio_new_bundle(&c, &bundle));

  Serial.println("2. PRESS ON ONCE NOW, then hands off (10 seconds)"); Serial.flush(); delay(50);
  pinMode(RESET_PIN, INPUT);
  countEdges(edges, 2400000000u);
  dedic_gpio_del_bundle(bundle);

  Serial.println("3. Checking each wire");
  bool good[5]; int level[5];
  for (int i = 0; i < 5; i++) {
    int d = pulledDifference(PIN[i]);
    level[i] = volts(PIN[i], GPIO_FLOATING);
    good[i] = d < 200;
    Serial.printf("  %-5s IO%-2d %s\n", NAME[i], PIN[i], good[i] ? "connected" : "NOT CONNECTED");
    if (!good[i]) problems++;
  }

  Serial.println("4. Checking RESET (IO7)");
  bool any = false, stopped = true;
  pinMode(RESET_PIN, OUTPUT); digitalWrite(RESET_PIN, LOW); delay(200);
  for (int i = 0; i < 5; i++) if (good[i]) { any = true; if (pulledDifference(PIN[i]) < 1500) stopped = false; }
  if (!any) fail("cannot check RESET until another wire is connected");
  else if (!stopped) { if (resetWorks) fail("IO7 does not switch the Casio off. RESET is loose, or swapped with RSTB"); }
  else Serial.println("  RESET IO7  connected");

  Serial.println("5. Looking for swapped wires");
  if (good[1] && good[2] && level[1] < 1000 && level[2] > 2000) fail("A0 and CSB look swapped");
  Serial.printf("  activity: SDA %lu, CLK %lu\n", (unsigned long)edges[3], (unsigned long)edges[4]);
  if (!good[3] || !good[4]) Serial.println("  SDA and CLK order not checked: connect both first");
  else if (edges[4] < 1000 && edges[3] < 1000) fail("no screen signals seen. Did the Casio turn on?");
  else if (edges[3] > edges[4]) fail("SDA and CLK look swapped");

  if (problems) { Serial.printf("RESULT: %d PROBLEM(S), see above. Fix, then tap RST.\n", problems); while (true) delay(1000); }
  Serial.println("RESULT: ALL WIRES CORRECT. Look at the screen for Hello.");
}

void loop() {
  static int n = 0;
  lcd.begin(500000);
  lcd.clear();
  lcd.setCursor(4, 4);
  lcd.printf("Hello %d", ++n);
  lcd.drawRoundRect(0, 0, 192, 63, 4);
  lcd.iconFill();
  lcd.display();
  delay(3000);
}
