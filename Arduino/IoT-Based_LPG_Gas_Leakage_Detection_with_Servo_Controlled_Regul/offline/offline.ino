#include <LiquidCrystal.h>
#include <Servo.h>

// LCD pins (RS, EN, D4, D5, D6, D7)
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// Pin Definitions
#define gasSensor A0
#define buzzer 3
#define relay 4   // ACTIVE HIGH relay

Servo myServo;

// Adjust this after testing
int gasThreshold = 300;

void setup() {
  pinMode(gasSensor, INPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(relay, OUTPUT);

  myServo.attach(6);

  lcd.begin(16, 2);

  // Initial OFF state
  digitalWrite(buzzer, LOW);
  digitalWrite(relay, HIGH);   // Relay OFF (fan OFF)
  myServo.write(0);           // Normal position

  lcd.setCursor(0, 0);
  lcd.print("LPG Detector");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();
}

void loop() {
  int gasValue = analogRead(gasSensor);

  // Display Gas Value
  lcd.setCursor(0, 0);
  lcd.print("Gas: ");
  lcd.print(gasValue);
  lcd.print("   "); // Clear extra digits

  if (gasValue > gasThreshold) {
    // 🔴 GAS DETECTED
    lcd.setCursor(0, 1);
    lcd.print("!! GAS LEAK !!");

    digitalWrite(buzzer, HIGH);  // Buzzer ON
    digitalWrite(relay, LOW);   // Relay ON (Fan ON)
    myServo.write(90);           // Close gas knob

  } else {
    // 🟢 SAFE CONDITION
    lcd.setCursor(0, 1);
    lcd.print("Status: SAFE ");

    digitalWrite(buzzer, LOW);   // Buzzer OFF
    digitalWrite(relay, HIGH);    // Relay OFF (Fan OFF)
    myServo.write(0);            // Normal position
  }

  delay(500);
}
