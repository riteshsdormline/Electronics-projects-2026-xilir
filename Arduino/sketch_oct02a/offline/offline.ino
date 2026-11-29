#include <Q2HX711.h>
#include <LiquidCrystal.h>

// LCD pins (RS, EN, D4, D5, D6, D7)
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// HX711 pins
const byte hx711_data_pin = A4;
const byte hx711_clock_pin = A5;

// Output alert pins
const int ALERT_PIN1 = 3;
const int ALERT_PIN2 = 4;

// Pressure threshold
const long PRESSURE_LIMIT = 95000;

Q2HX711 hx711(hx711_data_pin, hx711_clock_pin);

void setup() {
  Serial.begin(9600);

  pinMode(ALERT_PIN1, OUTPUT);
  pinMode(ALERT_PIN2, OUTPUT);
  digitalWrite(ALERT_PIN1, LOW);
  digitalWrite(ALERT_PIN2, LOW);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Pressure Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();
  lcd.print("P:");
}

void loop() {
  long rawValue = hx711.read();
  float pressure = rawValue / 100.0;  // adjust calibration if needed

  // Print to Serial
  Serial.print("Pressure: ");
  Serial.println(pressure, 0);

  // Display on LCD
  lcd.setCursor(0, 0);
  lcd.print("P: ");
  lcd.print(pressure, 0);
  lcd.print("    ");

  // If pressure is LOW
  if (pressure < PRESSURE_LIMIT) {
    lcd.setCursor(0, 1);
    lcd.print("LOW PRESSURE!");
    digitalWrite(ALERT_PIN1, HIGH);
    digitalWrite(ALERT_PIN2, HIGH);

    Serial.println("Offline alert: local outputs active; no SMS sent.");
  }
  else {
    lcd.setCursor(0, 1);
    lcd.print("NORMAL         ");
    digitalWrite(ALERT_PIN1, LOW);
    digitalWrite(ALERT_PIN2, LOW);
  }

  delay(1000);
}
