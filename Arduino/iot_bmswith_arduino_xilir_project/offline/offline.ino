
#include <LiquidCrystal.h>
#include <DHT.h>

// ==========================================
// ARDUINO UNO BATTERY MANAGEMENT SYSTEM
// OFFLINE VERSION
// ==========================================

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// DHT11
#define DHTPIN A1
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Sensor pins
#define ACS_PIN A0
#define RELAY_PIN A2
#define BATTERY_PIN A3

// ==========================================
// BATTERY VOLTAGE SETTINGS
// ==========================================

float referenceVoltage = 5.00;

// Direct battery connection
float batteryVoltage = 0.0;

// ==========================================
// ACS712 SETTINGS
// ==========================================

// ACS712 5A  = 0.185
// ACS712 20A = 0.100
// ACS712 30A = 0.066

float sensitivity = 0.100;
float zeroVoltage = 2.50;

// ==========================================
// FAN TEMPERATURE SETTINGS
// ==========================================

float fanONTemp = 32.0;
float fanOFFTemp = 29.0;

bool fanState = false;

// Active LOW relay
// LOW  = ON
// HIGH = OFF

// ==========================================
// READ BATTERY VOLTAGE
// ==========================================

float readBatteryVoltage() {

  long total = 0;

  for (int i = 0; i < 100; i++) {

    total += analogRead(BATTERY_PIN);

    delay(2);
  }

  float average = total / 100.0;

  float voltage = average * (referenceVoltage / 1023.0);

  return voltage;
}

// ==========================================
// ACS712 CALIBRATION
// ==========================================

void calibrateACS712() {

  long total = 0;

  for (int i = 0; i < 500; i++) {

    total += analogRead(ACS_PIN);

    delay(2);
  }

  zeroVoltage = (total / 500.0) * (5.0 / 1023.0);
}

// ==========================================
// READ BATTERY CURRENT
// ==========================================

float readCurrent() {

  long total = 0;

  for (int i = 0; i < 100; i++) {

    total += analogRead(ACS_PIN);
  }

  float average = total / 100.0;

  float voltage = average * (5.0 / 1023.0);

  float current = (voltage - zeroVoltage) / sensitivity;

  return current;
}

// ==========================================
// FAN CONTROL
// ==========================================

void controlFan(float temperature) {

  if (temperature >= fanONTemp) {

    fanState = true;
  }

  else if (temperature <= fanOFFTemp) {

    fanState = false;
  }

  digitalWrite(RELAY_PIN, fanState ? LOW : HIGH);
}

// ==========================================
// LCD DISPLAY
// ==========================================

void displayData(float batteryVoltage,
                 float current,
                 float temperature,
                 float humidity) {

  lcd.setCursor(0, 0);

  lcd.print("V:");
  lcd.print(batteryVoltage, 2);

  lcd.print(" I:");
  lcd.print(current, 2);
  lcd.print("A ");

  lcd.setCursor(0, 1);

  lcd.print("T:");
  lcd.print(temperature, 1);

  lcd.print(" H:");
  lcd.print(humidity, 0);

  lcd.print("% F:");
  lcd.print(fanState ? "ON " : "OFF");

}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(9600);

  lcd.begin(16, 2);

  dht.begin();

  pinMode(RELAY_PIN, OUTPUT);

  pinMode(BATTERY_PIN, INPUT);

  // Active LOW relay OFF
  digitalWrite(RELAY_PIN, HIGH);

  lcd.clear();

  lcd.print("Battery BMS");

  lcd.setCursor(0, 1);
  lcd.print("Initializing");

  delay(2000);

  // Calibrate ACS712 with zero current
  calibrateACS712();

  lcd.clear();

  lcd.print("BMS Ready");

  delay(1500);

  lcd.clear();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  // Read battery voltage
  batteryVoltage = readBatteryVoltage();

  // Read battery current
  float batteryCurrent = readCurrent();

  // Read DHT11
  float temperature = dht.readTemperature();

  float humidity = dht.readHumidity();

  // DHT11 error check
  if (isnan(temperature) || isnan(humidity)) {

    lcd.setCursor(0, 0);
    lcd.print("DHT11 Error     ");

    lcd.setCursor(0, 1);
    lcd.print("Check Sensor    ");

    delay(2000);

    return;
  }

  // Automatic fan control
  controlFan(temperature);

  // Display all parameters
  displayData(
    batteryVoltage,
    batteryCurrent,
    temperature,
    humidity
  );

  // Serial Monitor
  Serial.println("========================");

  Serial.print("Battery Voltage: ");
  Serial.print(batteryVoltage, 2);
  Serial.println(" V");

  Serial.print("Battery Current: ");
  Serial.print(batteryCurrent, 2);
  Serial.println(" A");

  Serial.print("Temperature: ");
  Serial.print(temperature, 1);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  Serial.print("Fan Status: ");
  Serial.println(fanState ? "ON" : "OFF");

  delay(1000);
}
