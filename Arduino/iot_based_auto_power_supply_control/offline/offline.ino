/*
  Automatic Power Supply Control System
  20x4 LCD (4-Bit Mode)
  ACTIVE LOW RELAY VERSION

  LCD Connections:
  RS -> 7
  EN -> 8
  D4 -> 9
  D5 -> 10
  D6 -> 11
  D7 -> 12

  Analog Inputs:
  A0 = Solar
  A1 = Mains
  A2 = Inverter
  A3 = Generator

  Relay Outputs:
  D2 = Solar Relay
  D3 = Mains Relay
  D4 = Inverter Relay
  D5 = Generator Relay

  Relay Logic:
  LOW  = Relay ON
  HIGH = Relay OFF
*/

#include <LiquidCrystal.h>

// LCD Pins
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// Analog Inputs
#define SOLAR_PIN     A0
#define MAINS_PIN     A1
#define INVERTER_PIN  A2
#define GENERATOR_PIN A3

// Relay Outputs
#define SOLAR_RELAY     2
#define MAINS_RELAY     3
#define INVERTER_RELAY  4
#define GENERATOR_RELAY 5

// Minimum good sensor voltage
float thresholdVoltage = 2.0;

void setup()
{
  Serial.begin(9600);

  // Relay pins
  pinMode(SOLAR_RELAY, OUTPUT);
  pinMode(MAINS_RELAY, OUTPUT);
  pinMode(INVERTER_RELAY, OUTPUT);
  pinMode(GENERATOR_RELAY, OUTPUT);

  // OFF all relays initially (ACTIVE LOW)
  digitalWrite(SOLAR_RELAY, HIGH);
  digitalWrite(MAINS_RELAY, HIGH);
  digitalWrite(INVERTER_RELAY, HIGH);
  digitalWrite(GENERATOR_RELAY, HIGH);

  // LCD Start
  lcd.begin(20, 4);

  lcd.setCursor(0, 0);
  lcd.print("AUTO POWER CTRL");

  lcd.setCursor(0, 1);
  lcd.print("ACTIVE LOW RELAY");

  delay(2000);
  lcd.clear();
}

void loop()
{
  // Read ADC values
  int solarADC     = analogRead(SOLAR_PIN);
  int mainsADC     = analogRead(MAINS_PIN);
  int inverterADC  = analogRead(INVERTER_PIN);
  int generatorADC = analogRead(GENERATOR_PIN);

  // Convert ADC to 0-5V
  float solarSensorV     = solarADC * (5.0 / 1023.0)*8;
  float mainsSensorV     = mainsADC * (5.0 / 1023.0);
  float inverterSensorV  = inverterADC * (5.0 / 1023.0)*1.2;
  float generatorSensorV = generatorADC * (5.0 / 1023.0)*4.2;

  // Convert to actual voltage
  float solarVoltage     = (solarSensorV / 5.0) * 16.0;
  float mainsVoltage     = (mainsSensorV / 5.0) * 220.0;
  float inverterVoltage  = (inverterSensorV / 5.0) * 12.0;
  float generatorVoltage = (generatorSensorV / 5.0) * 220.0;

  // Source availability
  bool solarOK     = solarSensorV >= thresholdVoltage;
  bool mainsOK     = mainsSensorV >= thresholdVoltage;
  bool inverterOK  = inverterSensorV >= thresholdVoltage;
  bool generatorOK = generatorSensorV >= thresholdVoltage;

  // OFF all relays first
  digitalWrite(SOLAR_RELAY, HIGH);
  digitalWrite(MAINS_RELAY, HIGH);
  digitalWrite(INVERTER_RELAY, HIGH);
  digitalWrite(GENERATOR_RELAY, HIGH);

  String activeSource = "ALL OFF";

  // Priority Logic
  if (solarOK)
  {
    digitalWrite(SOLAR_RELAY, LOW);
    activeSource = "SOLAR";
  }
  else if (mainsOK)
  {
    digitalWrite(MAINS_RELAY, LOW);
    activeSource = "MAINS";
  }
  else if (inverterOK)
  {
    digitalWrite(INVERTER_RELAY, LOW);
    activeSource = "INVERTER";
  }
  else if (generatorOK)
  {
    digitalWrite(GENERATOR_RELAY, LOW);
    activeSource = "GENERATOR";
  }

  // LCD Display

  // Row 1
  lcd.setCursor(0, 0);
  lcd.print("Solar:");
  lcd.print(solarVoltage, 1);
  lcd.print("V   ");

  // Row 2
  lcd.setCursor(0, 1);
  lcd.print("Mains:");
  lcd.print(mainsVoltage, 0);
  lcd.print("V   ");

  // Row 3
  lcd.setCursor(0, 2);
  lcd.print("Inv:");
  lcd.print(inverterVoltage, 1);
  lcd.print("V  ");
 lcd.setCursor(11, 2);
  lcd.print("Gen:");
  lcd.print(generatorVoltage, 0);
  lcd.print("V ");

  // Row 4
  lcd.setCursor(0, 3);
  lcd.print("Active:");
  lcd.print(activeSource);
  lcd.print("      ");

  // Serial Monitor
  Serial.print("Solar: ");
  Serial.print(solarVoltage);

  Serial.print("V  Mains: ");
  Serial.print(mainsVoltage);

  Serial.print("V  Inverter: ");
  Serial.print(inverterVoltage);

  Serial.print("V  Generator: ");
  Serial.print(generatorVoltage);

  Serial.print("V  Active: ");
  Serial.println(activeSource);

  delay(1000);
}
