// Version 3. Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.
// Checks the new IO13 wire, then keeps the screen powered while the Casio chip goes off.
#include <SPI.h>
#include <CasioST75256.h>
#include <driver/gpio.h>

const int CS = 10, A0_ = 9, RSTB = 8, CLK = 12, DAT = 11, CASIO = 7;
const int PIN[5] = {RSTB, A0_, CS, DAT, CLK};
SPIClass lcdSpi(FSPI);
CasioST75256 lcd(CS, A0_, RSTB, CLK, DAT, &lcdSpi);

int lcdPower() { int a = analogReadMilliVolts(13), b = analogReadMilliVolts(14); return a > b ? a : b; }

void powerOn() {
  for (int p = 13; p <= 14; p++) { gpio_set_level((gpio_num_t)p, 1); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
}
void powerFree() { pinMode(13, INPUT); pinMode(14, INPUT); }
void listenOnly() { for (int i = 0; i < 5; i++) pinMode(PIN[i], INPUT); }

void takeOver() {                     // start from the level each wire already has
  for (int i = 0; i < 5; i++) {
    int v = digitalRead(PIN[i]);
    digitalWrite(PIN[i], v); pinMode(PIN[i], OUTPUT); digitalWrite(PIN[i], v);
  }
}

void cmd(uint8_t c) {
  digitalWrite(CLK, LOW); digitalWrite(A0_, LOW); digitalWrite(CS, LOW); delayMicroseconds(5);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(DAT, (c >> i) & 1); delayMicroseconds(5);
    digitalWrite(CLK, HIGH); delayMicroseconds(5);
    digitalWrite(CLK, LOW);  delayMicroseconds(5);
  }
  digitalWrite(CS, HIGH);
}

void hello(const char *s) {
  lcd.begin(200000);
  lcd.clear(); lcd.setCursor(4, 4); lcd.print(s); lcd.iconFill(); lcd.display();
}

void setup() {
  Serial.begin(115200);
  listenOnly(); powerFree();
  pinMode(CASIO, OUTPUT); digitalWrite(CASIO, LOW);
  delay(3000);
  Serial.printf("SCREEN POWER, casio off: %d mV\n", lcdPower());

  Serial.println("STAGE 1: press ON, wait for the Casio picture (12 s)");
  pinMode(CASIO, INPUT);
  for (int i = 0; i < 6; i++) { delay(2000); Serial.printf("SCREEN POWER, casio on: %d mV\n", lcdPower()); }
  int mv = lcdPower();
  Serial.println(mv > 2500 ? "RESULT: IO13 wire is good" : "RESULT: IO13 wire does NOT see the screen power");

  if (mv > 2500) powerOn();           // same level as the Casio gives, so nothing fights
  takeOver();
  pinMode(CASIO, OUTPUT); digitalWrite(CASIO, LOW);
  Serial.println("STAGE 2: Casio off, screen power kept on. Picture still there? (6 s)");
  delay(6000);

  Serial.println("STAGE 3: does it flip dark/light? (6 s)");
  for (int i = 0; i < 3; i++) { cmd(0x30); cmd(0xA7); delay(1000); cmd(0x30); cmd(0xA6); delay(1000); }

  Serial.println("STAGE 4: Hello A? (8 s)");
  powerOn(); hello("Hello A");
  delay(8000);

  Serial.println("STAGE 5: power off and on, then Hello B?");
  lcdSpi.end(); listenOnly(); powerFree(); delay(1500);
  Serial.printf("SCREEN POWER, released: %d mV\n", lcdPower());
  powerOn(); delay(300); hello("Hello B");
  Serial.println("DONE. Hello B should stay on the screen.");
}

void loop() {}
