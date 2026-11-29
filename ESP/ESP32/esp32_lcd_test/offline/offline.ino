#include <LiquidCrystal.h>

// LCD pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(19, 22, 18, 21, 4, 5);

void setup() {
  lcd.begin(20, 4);  // 20 columns, 4 rows
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("LCD Test Success");
}

void loop() {
  lcd.setCursor(0, 1);
  lcd.print("Uptime: ");
  lcd.print(millis() / 1000);
  lcd.print("s          ");

  delay(500);
}
