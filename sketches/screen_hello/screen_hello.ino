// Arduino: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.
// The ESP32 powers the Casio screen itself, because the Casio chip normally does that.
// New wire: ESP32 IO13 -> the VCC pad beside the screen ribbon.
#include <SPI.h>
#include <CasioST75256.h>

const int CASIO_RESET = 7;
const int LCD_POWER[2] = {13, 14};    // both holes of the IO14/IO13 row, so either one works
SPIClass lcdSpi(FSPI);
CasioST75256 lcd(10, 9, 8, 12, 11, &lcdSpi);   // CS, A0, RSTB, CLK, SDA
int n = 0;

void setup() {
  Serial.begin(115200);
  digitalWrite(CASIO_RESET, LOW);
  pinMode(CASIO_RESET, OUTPUT);
  digitalWrite(CASIO_RESET, LOW);     // Casio chip off first...
  delay(200);
  for (int p : LCD_POWER) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }   // ...then screen power on
  delay(200);
}

void loop() {                         // starts the screen again every 3 s, so a loose wire can recover
  lcd.begin(500000);
  lcd.clear();
  lcd.setCursor(4, 4);
  lcd.printf("Hello %d", ++n);
  lcd.drawRoundRect(0, 0, 192, 63, 4);
  lcd.iconFill();
  lcd.display();
  Serial.printf("sent Hello %d\n", n);
  delay(3000);
}
