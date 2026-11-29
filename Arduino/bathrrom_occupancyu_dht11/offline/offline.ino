
#include <LiquidCrystal.h>
#include <DHT.h>

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// DHT11 sensor
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// LEDs
const int RED_LED = 3;
const int GREEN_LED = 4;

// Humidity threshold for fog indication
const float FOG_THRESHOLD = 60.0;

void setup() {
  lcd.begin(16, 2);
  dht.begin();

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("FOG DETECTOR");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    // Sensor error: turn both LEDs off
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);

    lcd.setCursor(0, 0);
    lcd.print("DHT11 ERROR     ");
    lcd.setCursor(0, 1);
    lcd.print("Check sensor    ");
  } else {
    // Row 1: temperature
    lcd.setCursor(0, 0);
    lcd.print("Temp:");
    lcd.print(temperature, 1);
    lcd.write(byte(223));
    lcd.print("C      ");

    // Row 2: humidity-based fog status
    lcd.setCursor(0, 1);

    if (humidity > FOG_THRESHOLD) {
      lcd.print("Fog:");
      lcd.print(humidity, 0);
      lcd.print("% DETECTED ");

      digitalWrite(RED_LED, HIGH);
      digitalWrite(GREEN_LED, LOW);
    } else {
      lcd.print("Fog:");
      lcd.print(humidity, 0);
      lcd.print("% NO FOG    ");

      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, HIGH);
    }
  }

  delay(2000);
}
e
