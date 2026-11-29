#include <LiquidCrystal.h>
#include <DHT.h>

LiquidCrystal lcd(7, 8 , 9, 10, 11, 12);

// DHT11 Configuration
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Analog Pins
const int LDR_PINS[4] = {A0, A1, A2, A3};
const int SOLAR_PIN = A4;
const int ACS_PIN = A5;

// Calibration Constants (Adjust for your specific ACS712 module)
// 5A module = 0.185 | 20A module = 0.100 | 30A module = 0.066
const float ACS_SENSITIVITY = 0.185;
const float VREF = 5.0;              // Arduino 5V rail

unsigned long lastPageSwitch = 0;
int displayPage = 0;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Solar Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(1500);
  lcd.clear();
}

void loop() {
  // 1. Read 4 LDRs (Raw 0 - 1023)
  int ldr[4];
  for (int i = 0; i < 4; i++) {
    ldr[i] = analogRead(LDR_PINS[i]);
  }

  // 2. Read Solar Voltage (10k + 10k divider doubles the measured pin voltage)
  int rawSolar = analogRead(SOLAR_PIN);
  float pinVoltage = (rawSolar * VREF) / 1023.0;
  float solarVoltage = pinVoltage * 2.0;

  // 3. Read ACS712 Current (Averaged over 50 samples to reduce noise)
  long acsSum = 0;
  for (int i = 0; i < 50; i++) {
    acsSum += analogRead(ACS_PIN);
  }
  float acsVoltage = ((acsSum / 50.0) * VREF) / 1023.0;
  float currentAmps = (acsVoltage - (VREF / 2.0)) / ACS_SENSITIVITY;
  if (abs(currentAmps) < 0.05) currentAmps = 0.0; // Deadband to filter zero-point noise

  // 4. Read DHT11 Temperature & Humidity
  float humidity = dht.readHumidity();
  float tempC = dht.readTemperature();

  // Switch display page every 2.5 seconds
  if (millis() - lastPageSwitch >= 2500) {
    lastPageSwitch = millis();
    displayPage = (displayPage + 1) % 2;
    lcd.clear();
  }

  // Render Display Pages
  if (displayPage == 0) {
    // Page 1: Solar Voltage, Current, Temp, Humidity
    lcd.setCursor(0, 0);
    lcd.print("V:");
    lcd.print(solarVoltage, 1);
    lcd.print("V I:");
    lcd.print(currentAmps, 2);
    lcd.print("A");

    lcd.setCursor(0, 1);
    if (isnan(tempC) || isnan(humidity)) {
      lcd.print("DHT11 Read Error");
    } else {
      lcd.print("T:");
      lcd.print((int)tempC);
      lcd.print("C  H:");
      lcd.print((int)humidity);
      lcd.print("%");
    }
  } else {
    // Page 2: All 4 LDR Values
    lcd.setCursor(0, 0);
    lcd.print("L1:");
    lcd.print(ldr[0]);
    lcd.setCursor(8, 0);
    lcd.print("L2:");
    lcd.print(ldr[1]);

    lcd.setCursor(0, 1);
    lcd.print("L3:");
    lcd.print(ldr[2]);
    lcd.setCursor(8, 1);
    lcd.print("L4:");
    lcd.print(ldr[3]);
  }

  delay(200);
}
