
#include <LiquidCrystal.h>

// LCD connections
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// Component pins
#define VOLTAGE_PIN A1
#define RELAY_PIN A0
#define BUTTON_PIN A2

// Voltage divider resistors
const float R1 = 10000.0;
const float R2 = 10000.0;

// Arduino reference voltage
const float REF_VOLTAGE = 5.0;

// Relay state
bool relayState = false;

// Button variables
int lastButtonState = HIGH;
int buttonState = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Voltage measurement
float solarVoltage = 0.0;

void setup() {
  Serial.begin(9600);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Relay initially OFF (active HIGH module assumed)
  digitalWrite(RELAY_PIN, LOW);

  // Initialize LCD
  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("Solar Monitor");

  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  delay(2000);
  lcd.clear();
}

void readSolarVoltage() {
  int sensorValue = analogRead(VOLTAGE_PIN);

  float adcVoltage = sensorValue * (REF_VOLTAGE / 1023.0);

  solarVoltage = adcVoltage * ((R1 + R2) / R2);
}

void checkButton() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;

      if (buttonState == LOW) {
        relayState = !relayState;

        digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);
      }
    }
  }

  lastButtonState = reading;
}

void displayData() {
  lcd.setCursor(0, 0);
  lcd.print("Solar: ");
  lcd.print(solarVoltage, 2);
  lcd.print("V   ");

  lcd.setCursor(0, 1);

  if (relayState) {
    lcd.print("Relay: ON       ");
  } else {
    lcd.print("Relay: OFF      ");
  }
}

void loop() {
  readSolarVoltage();

  checkButton();

  displayData();

  Serial.print("Solar Voltage: ");
  Serial.print(solarVoltage, 2);
  Serial.print(" V | Relay: ");
  Serial.println(relayState ? "ON" : "OFF");

  delay(200);
}
