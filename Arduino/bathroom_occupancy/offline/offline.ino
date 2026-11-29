#include <LiquidCrystal.h>

// LCD pins
// RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// PIR
const int PIR_PIN = 4;

// LEDs
const int OCCUPIED_LED = 2;
const int AVAILABLE_LED = 3;

void setup() {

  // PIR
  pinMode(PIR_PIN, INPUT);

  // LEDs
  pinMode(OCCUPIED_LED, OUTPUT);
  pinMode(AVAILABLE_LED, OUTPUT);

  // LCD
  lcd.begin(16, 2);

  // Initial screen
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Bathroom");
  lcd.setCursor(0, 1);
  lcd.print("Available");

  digitalWrite(OCCUPIED_LED, LOW);
  digitalWrite(AVAILABLE_LED, HIGH);

  delay(1000);
}

void loop() {

  int pirState = digitalRead(PIR_PIN);

  if (pirState == HIGH) {

    // Bathroom occupied
    digitalWrite(OCCUPIED_LED, HIGH);
    digitalWrite(AVAILABLE_LED, LOW);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("    Bathroom");
    lcd.setCursor(0, 1);
    lcd.print("    OCCUPIED");

  }
  else {

    // Bathroom available
    digitalWrite(OCCUPIED_LED, LOW);
    digitalWrite(AVAILABLE_LED, HIGH);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("    Bathroom");
    lcd.setCursor(0, 1);
    lcd.print("    AVAILABLE");
  }

  delay(300);
}
