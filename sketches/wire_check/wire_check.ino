// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.
// Checks how well each thin signal wire connects, while the Casio is on and idle.
#include "driver/gpio.h"

const int PIN[5] = {8, 9, 10, 11, 12};
const char *NAME[5] = {"RSTB", "A0", "CS", "SDA", "CLK"};

int volts(int pin, gpio_pull_mode_t pull) {
  analogReadMilliVolts(pin);                       // switches the pin to measuring
  gpio_set_pull_mode((gpio_num_t)pin, pull);       // then pull gently on the wire
  delay(5);
  return analogReadMilliVolts(pin);
}

void setup() {
  Serial.begin(115200);
  pinMode(7, OUTPUT); digitalWrite(7, LOW);
  delay(3000);
  pinMode(7, INPUT);
  Serial.println("PRESS ON, then don't touch (10 seconds)");
  delay(10000);
}

void loop() {
  Serial.println("-----");
  for (int i = 0; i < 5; i++) {
    int worst = 0, up = 0, down = 0;
    for (int k = 0; k < 20; k++) {
      int u = volts(PIN[i], GPIO_PULLUP_ONLY), d = volts(PIN[i], GPIO_PULLDOWN_ONLY);
      if (abs(u - d) >= worst) { worst = abs(u - d); up = u; down = d; }
    }
    gpio_set_pull_mode((gpio_num_t)PIN[i], GPIO_FLOATING);
    Serial.printf("%-4s (IO%d): %s   %d / %d mV\n", NAME[i], PIN[i], worst < 200 ? "GOOD" : "BAD ", up, down);
  }
  delay(3000);
}
