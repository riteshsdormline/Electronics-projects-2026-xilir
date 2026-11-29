
#include <LiquidCrystal.h>
#include <DHT.h>

// ===== LCD: D7 to D12 =====
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ===== Sensors and relay =====
#define DHTPIN 2
#define DHTTYPE DHT11

#define ACS_PIN A2
#define VOLTAGE_PIN A1
#define RELAY_PIN A0

DHT dht(DHTPIN, DHTTYPE);

// ===== Voltage divider =====
// R1 = 56k, R2 = 10k
const float R1 = 56000.0;
const float R2 = 10000.0;
const float ADC_REFERENCE = 5.0;

// ===== ACS712 configuration =====
// Default below is for ACS712-20A (100mV/A).
// 5A version: 0.185
// 20A version: 0.100
// 30A version: 0.066
const float ACS_SENSITIVITY = 0.100;
float zeroCurrentVoltage = 2.50;

// Many relay modules are active LOW.
// Change this if your module works in reverse.
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

unsigned long previousRead = 0;
const unsigned long READ_INTERVAL = 2000;

void setup() {
  Serial.begin(9600);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  lcd.begin(16, 2);
  dht.begin();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Testing");
  lcd.setCursor(0, 1);
  lcd.print("Please wait...");
  delay(2000);

  // Calibrate ACS712 zero-current offset.
  // Keep the measured current at zero during startup.
  long total = 0;

  for (int i = 0; i < 200; i++) {
    total += analogRead(ACS_PIN);
    delay(5);
  }

  zeroCurrentVoltage =
      (total / 200.0) * ADC_REFERENCE / 1023.0;

  Serial.println("Arduino sensor test started");
  Serial.println("Commands: ON or OFF for relay");
  Serial.print("ACS712 zero offset: ");
  Serial.println(zeroCurrentVoltage, 3);
}

void loop() {
  // ===== Relay control through Serial Monitor =====
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();

    if (command == "ON") {
      digitalWrite(RELAY_PIN, RELAY_ON);
      Serial.println("Relay ON");
    } else if (command == "OFF") {
      digitalWrite(RELAY_PIN, RELAY_OFF);
      Serial.println("Relay OFF");
    }
  }

  if (millis() - previousRead >= READ_INTERVAL) {
    previousRead = millis();

    // ===== DHT11 =====
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    // ===== Voltage divider =====
    int voltageRaw = analogRead(VOLTAGE_PIN);

    float measuredPinVoltage =
        voltageRaw * ADC_REFERENCE / 1023.0;

    float inputVoltage =
        measuredPinVoltage * (R1 + R2) / R2;

    // ===== ACS712 =====
    // Average multiple readings to reduce noise.
    long currentTotal = 0;

    for (int i = 0; i < 100; i++) {
      currentTotal += analogRead(ACS_PIN);
      delayMicroseconds(500);
    }

    float currentRaw = currentTotal / 100.0;

    float sensorVoltage =
        currentRaw * ADC_REFERENCE / 1023.0;

    float currentAmps =
        (sensorVoltage - zeroCurrentVoltage)
        / ACS_SENSITIVITY;

    // This is a DC current estimate, not a true RMS
    // AC current measurement.
    Serial.println("\n--- Sensor Readings ---");

    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("DHT11: Read failed");
    } else {
      Serial.print("Temperature: ");
      Serial.print(temperature, 1);
      Serial.println(" C");

      Serial.print("Humidity: ");
      Serial.print(humidity, 1);
      Serial.println(" %");
    }

    Serial.print("Voltage: ");
    Serial.print(inputVoltage, 2);
    Serial.println(" V");

    Serial.print("ACS712 sensor output: ");
    Serial.print(sensorVoltage, 3);
    Serial.println(" V");

    Serial.print("Current estimate: ");
    Serial.print(currentAmps, 2);
    Serial.println(" A");

    Serial.print("Relay pin state: ");
    Serial.println(digitalRead(RELAY_PIN) == RELAY_ON
                    ? "ON" : "OFF");

    // ===== LCD display =====
    lcd.clear();

    lcd.setCursor(0, 0);
    if (isnan(temperature) || isnan(humidity)) {
      lcd.print("DHT11 Error");
    } else {
      lcd.print("T:");
      lcd.print(temperature, 0);
      lcd.print("C H:");
      lcd.print(humidity, 0);
      lcd.print("%");
    }

    lcd.setCursor(0, 1);
    lcd.print("V:");
    lcd.print(inputVoltage, 1);
    lcd.print(" I:");
    lcd.print(currentAmps, 1);
  }
}
