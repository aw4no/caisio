// Key and battery test for the soldered ESP32-S3-WROOM-1-N16R8 board.
// Arduino: board "ESP32S3 Dev Module", USB CDC On Boot: Enabled, Flash 16MB, PSRAM: OPI. Monitor 115200.
// Wi-Fi and Bluetooth are never started.
const int ROW[9] = {4,5,6,7,15,16,17,18,8};
const int COL[6] = {14,13,12,11,10,9};
const char* NAME[9][6] = {
  {"ON","HOME","","UP","","PGUP"},
  {"SETTINGS","BACK","LEFT","OK","RIGHT","PGDN"},
  {"SHIFT","VARIABLE","FUNCTION","DOWN","CATALOG","TOOLS"},
  {"X","FRAC","SQRT","POWER","SQUARE","LOG"},
  {"ANS","SIN","COS","TAN","(",")"},
  {"7","8","9","","DEL","AC"},
  {"4","5","6","","*","/"},
  {"1","2","3","","+","-"},
  {"0",".","EXP","","FORMAT","EXE"}};
bool held[9][6];
unsigned long last = 0;

void setup() {
  Serial.begin(115200);
  for (int r = 0; r < 9; r++) pinMode(ROW[r], INPUT);
  for (int c = 0; c < 6; c++) pinMode(COL[c], INPUT_PULLUP);
}

void loop() {
  for (int r = 0; r < 9; r++) {
    pinMode(ROW[r], OUTPUT);
    digitalWrite(ROW[r], LOW);
    delayMicroseconds(50);
    for (int c = 0; c < 6; c++) {
      bool down = digitalRead(COL[c]) == LOW;
      if (down && !held[r][c]) Serial.println(NAME[r][c]);
      held[r][c] = down;
    }
    pinMode(ROW[r], INPUT);
  }
  if (millis() - last > 5000) {  // battery voltage through the 1:2 divider on GPIO1
    last = millis();
    Serial.printf("Battery %.2f V\n", analogReadMilliVolts(1) * 2 / 1000.0);
  }
  delay(15);
}
