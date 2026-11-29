#include <LiquidCrystal.h>

// RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

void setup()// Automatic Irrigation System
// Soil Wet  -> Water Pump OFF
// Soil Dry  -> Water Pump ON

int moistureSensor = A0;   // Soil moisture sensor AO pin
int relayPin = 7;          // Relay IN pin

int moistureValue = 0;

// Threshold value
// Is value ko sensor ke according adjust karna padega
int threshold = 500;

void setup()
{
  Serial.begin(9600);

  pinMode(relayPin, OUTPUT);

  // Starting me pump OFF
  digitalWrite(relayPin, HIGH);

  Serial.println("Automatic Irrigation System Started");
}

void loop()
{
  // Soil moisture read karo
  moistureValue = analogRead(moistureSensor);

  Serial.print("Moisture Value: ");
  Serial.println(moistureValue);

  // Generally:
  // Higher value = Dry soil
  // Lower value = Wet soil

  if (moistureValue > threshold)
  {
    // Soil DRY hai
    Serial.println("Soil is DRY -> Pump ON");

    digitalWrite(relayPin, LOW);   // Relay ON
  }
  else
  {
    // Soil WET hai
    Serial.println("Soil is WET -> Pump OFF");

    digitalWrite(relayPin, HIGH);  // Relay OFF
  }

  delay(1000);
}
{
  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("Hello World !");
}

void loop()
{
}
