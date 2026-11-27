
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>

// ============================================
// IOT SOLAR PANEL PARAMETER MONITORING SYSTEM
// ARDUINO UNO + ESP8266 ESP-01 + THINGSPEAK
// ============================================

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP8266: Arduino RX, Arduino TX
// ESP TX -> D5
// ESP RX -> D6 through voltage divider
SoftwareSerial esp8266(5, 6);

// ============================================
// SENSOR PINS
// ============================================

#define LDR_PIN A0
#define ACS_PIN A1
#define VOLTAGE_PIN A2
#define DHT_PIN A3
#define BATTERY_PIN A4

// DHT11
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ============================================
// WIFI CONFIGURATION
// ============================================

const char WIFI_SSID[] = "project";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Enter your Solar Monitoring Channel Write API Key
const char API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ============================================
// CALIBRATION SETTINGS
// ============================================

const float ADC_REFERENCE = 5.00;

const float VOLTAGE_DIVIDER_RATIO = 5.70;

// Single 18650 connected directly to A4
const float BATTERY_DIVIDER_RATIO = 1.00;

// ACS712 20A
const float ACS_SENSITIVITY = 0.100;

// ============================================
// SENSOR VARIABLES
// ============================================

float zeroOffsetVoltage = 2.50;

float solarVoltage = 0.0;
float solarCurrent = 0.0;
float batteryVoltage = 0.0;

float temperature = NAN;
float humidity = NAN;

int lightRaw = 0;
int lightPercentage = 0;

bool wifiConnected = false;

// ============================================
// TIMERS
// ============================================

unsigned long previousDHTMillis = 0;
unsigned long previousLCDMillis = 0;
unsigned long previousUploadMillis = 0;
unsigned long previousWiFiMillis = 0;
unsigned long previousSerialMillis = 0;

const unsigned long DHT_INTERVAL = 2000;
const unsigned long LCD_INTERVAL = 500;
const unsigned long UPLOAD_INTERVAL = 20000;
const unsigned long WIFI_RETRY_INTERVAL = 30000;
const unsigned long SERIAL_INTERVAL = 2000;

// ============================================
// ACS712 ZERO CURRENT CALIBRATION
// ============================================

void calibrateACS712() {

  long total = 0;

  // Keep current disconnected during calibration
  for (int i = 0; i < 500; i++) {
    total += analogRead(ACS_PIN);
    delay(2);
  }

  float averageADC = total / 500.0;

  zeroOffsetVoltage =
    (averageADC * ADC_REFERENCE) / 1023.0;
}

// ============================================
// READ SOLAR VOLTAGE
// ============================================

float readSolarVoltage() {

  int raw = analogRead(VOLTAGE_PIN);

  float sensorVoltage =
    (raw * ADC_REFERENCE) / 1023.0;

  return sensorVoltage * VOLTAGE_DIVIDER_RATIO;
}

// ============================================
// READ BATTERY VOLTAGE
// ============================================

float readBatteryVoltage() {

  int raw = analogRead(BATTERY_PIN);

  float sensorVoltage =
    (raw * ADC_REFERENCE) / 1023.0;

  return sensorVoltage * BATTERY_DIVIDER_RATIO;
}

// ============================================
// READ ACS712 CURRENT
// ============================================

float readSolarCurrent() {

  long total = 0;

  for (int i = 0; i < 20; i++) {
    total += analogRead(ACS_PIN);
  }

  float averageADC = total / 20.0;

  float sensorVoltage =
    (averageADC * ADC_REFERENCE) / 1023.0;

  float current =
    (sensorVoltage - zeroOffsetVoltage)
    / ACS_SENSITIVITY;

  return current;
}

// ============================================
// READ LDR LIGHT INTENSITY
// ============================================

int readLightIntensity() {

  lightRaw = analogRead(LDR_PIN);

  // LDR connected to 5V
  // 10k resistor connected from A0 to GND

  lightPercentage =
    map(lightRaw, 0, 1023, 0, 100);

  return constrain(lightPercentage, 0, 100);
}

// ============================================
// READ DHT11
// ============================================

void readDHTSensor() {

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t)) {
    humidity = h;
    temperature = t;
  }
}

// ============================================
// LCD LINE PRINTING
// Always fill exactly 16 characters
// ============================================

void printLCDLine(byte row, const char* text) {

  lcd.setCursor(0, row);

  byte length = strlen(text);

  lcd.print(text);

  for (byte i = length; i < 16; i++) {
    lcd.print(' ');
  }
}

// ============================================
// LCD DISPLAY - ALL READINGS ON ONE SCREEN
// ============================================

void displayParameters() {

  char solarText[8];
  char currentText[8];
  char batteryText[8];

  char line1[17];
  char line2[17];

  dtostrf(solarVoltage, 4, 1, solarText);
  dtostrf(solarCurrent, 3, 1, currentText);
  dtostrf(batteryVoltage, 4, 2, batteryText);

  // LINE 1:
  // L080 S18.2 I1.2
  snprintf(line1, sizeof(line1),
           "L%03d S%s I%s",
           lightPercentage,
           solarText,
           currentText);

  // LINE 2:
  // B4.10 T28 H60

  if (!isnan(temperature) && !isnan(humidity)) {

    snprintf(line2, sizeof(line2),
             "B%s T%02d H%02d",
             batteryText,
             (int)temperature,
             (int)humidity);

  } else {

    snprintf(line2, sizeof(line2),
             "B%s T-- H--",
             batteryText);
  }

  printLCDLine(0, line1);
  printLCDLine(1, line2);
}

// ============================================
// ESP8266 RESPONSE FUNCTION
// ============================================

bool waitFor(const char* target, unsigned long timeout) {

  String response = "";

  unsigned long start = millis();

  while (millis() - start < timeout) {

    while (esp8266.available()) {

      char c = esp8266.read();

      Serial.write(c);

      response += c;

      if (response.indexOf(target) >= 0) {
        return true;
      }

      if (response.indexOf("FAIL") >= 0 ||
          response.indexOf("ERROR") >= 0) {

        if (strcmp(target, "FAIL") != 0) {
          return false;
        }
      }

      if (response.length() > 300) {
        response.remove(0, 150);
      }
    }
  }

  return false;
}

// ============================================
// SEND AT COMMAND
// ============================================

bool sendAT(const char* command,
            const char* expected,
            unsigned long timeout) {

  while (esp8266.available()) {
    esp8266.read();
  }

  esp8266.println(command);

  return waitFor(expected, timeout);
}

// ============================================
// ESP8266 BAUD DETECTION
// ============================================

bool espBegin() {

  esp8266.begin(9600);

  delay(100);

  if (sendAT("AT", "OK", 2000)) {

    Serial.println("ESP8266 found at 9600");

    return true;
  }

  Serial.println("Trying ESP8266 at 115200...");

  esp8266.begin(115200);

  delay(100);

  esp8266.println("AT+UART_DEF=9600,8,1,0,0");

  delay(300);

  esp8266.println("AT+CIOBAUD=9600");

  delay(300);

  esp8266.begin(9600);

  delay(200);

  if (sendAT("AT", "OK", 2000)) {

    Serial.println("ESP8266 switched to 9600");

    return true;
  }

  return false;
}

// ============================================
// WIFI CONNECTION
// ============================================

bool connectWiFi() {

  Serial.println("Checking ESP8266...");

  if (!espBegin()) {

    Serial.println("ESP8266 not responding");

    return false;
  }

  sendAT("ATE0", "OK", 2000);

  sendAT("AT+CWMODE=1", "OK", 3000);

  sendAT("AT+CIPMUX=0", "OK", 3000);

  char command[150];

  snprintf(command, sizeof(command),
           "AT+CWJAP=\"%s\",\"%s\"",
           WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Connecting to WiFi...");

  if (sendAT(command, "OK", 25000)) {

    Serial.println("WiFi connected!");

    return true;
  }

  Serial.println("WiFi connection failed");

  return false;
}

// ============================================
// THINGSPEAK UPLOAD
// ============================================

bool uploadThingSpeak() {

  char request[350];

  char solarText[12];
  char currentText[12];
  char batteryText[12];
  char tempText[12];
  char humidityText[12];

  dtostrf(solarVoltage, 1, 2, solarText);
  dtostrf(solarCurrent, 1, 2, currentText);
  dtostrf(batteryVoltage, 1, 2, batteryText);

  if (!isnan(temperature) && !isnan(humidity)) {

    dtostrf(temperature, 1, 1, tempText);
    dtostrf(humidity, 1, 1, humidityText);

  } else {

    strcpy(tempText, "-1");
    strcpy(humidityText, "-1");
  }

  snprintf(request, sizeof(request),

    "GET /update?api_key=%s"
    "&field1=%d"
    "&field2=%s"
    "&field3=%s"
    "&field4=%s"
    "&field5=%s"
    "&field6=%s HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n\r\n",

    API_KEY,
    lightPercentage,
    solarText,
    currentText,
    batteryText,
    tempText,
    humidityText
  );

  Serial.println("Starting ThingSpeak upload...");

  if (!sendAT(
      "AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80",
      "OK",
      10000)) {

    Serial.println("TCP connection failed");

    sendAT("AT+CIPCLOSE", "OK", 2000);

    return false;
  }

  char sendCommand[30];

  snprintf(sendCommand, sizeof(sendCommand),
           "AT+CIPSEND=%u",
           (unsigned int)strlen(request));

  if (!sendAT(sendCommand, ">", 5000)) {

    Serial.println("CIPSEND failed");

    sendAT("AT+CIPCLOSE", "OK", 2000);

    return false;
  }

  esp8266.print(request);

  bool sent = waitFor("SEND OK", 10000);

  if (sent) {

    Serial.println("ThingSpeak request sent");

  } else {

    Serial.println("ThingSpeak transmission failed");
  }

  sendAT("AT+CIPCLOSE", "OK", 3000);

  return sent;
}

// ============================================
// SERIAL MONITOR
// ============================================

void printReadings() {

  Serial.println("============================");

  Serial.print("Light: ");
  Serial.print(lightPercentage);
  Serial.println("%");

  Serial.print("Solar Voltage: ");
  Serial.print(solarVoltage, 2);
  Serial.println(" V");

  Serial.print("Solar Current: ");
  Serial.print(solarCurrent, 2);
  Serial.println(" A");

  Serial.print("18650 Battery Voltage: ");
  Serial.print(batteryVoltage, 2);
  Serial.println(" V");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("WiFi: ");
  Serial.println(wifiConnected ? "CONNECTED" : "DISCONNECTED");

  Serial.println("============================");
}

// ============================================
// SETUP
// ============================================

void setup() {

  Serial.begin(9600);

  lcd.begin(16, 2);

  dht.begin();

  // Show project name first
  lcd.clear();

  printLCDLine(0, "IOT SOLAR PANEL");
  printLCDLine(1, "MONITOR SYSTEM");

  delay(2000);

  // ACS712 calibration
  calibrateACS712();

  Serial.println("ACS712 calibration complete");

  // Initial sensor readings
  solarVoltage = readSolarVoltage();

  solarCurrent = readSolarCurrent();

  batteryVoltage = readBatteryVoltage();

  readLightIntensity();

  // Initial DHT11 reading
  readDHTSensor();

  // Show readings before WiFi connection
  lcd.clear();

  displayParameters();

  // ESP8266 WiFi connection
  previousWiFiMillis = millis();

  wifiConnected = connectWiFi();

  // Keep LCD on readings after WiFi attempt
  displayParameters();

  // First upload immediately
  previousUploadMillis = millis() - UPLOAD_INTERVAL;

  previousDHTMillis = millis();
  previousLCDMillis = millis();
  previousSerialMillis = millis();
}

// ============================================
// MAIN LOOP
// ============================================

void loop() {

  unsigned long currentMillis = millis();

  // Read solar parameters
  solarVoltage = readSolarVoltage();

  solarCurrent = readSolarCurrent();

  // Read battery voltage
  batteryVoltage = readBatteryVoltage();

  // Read light intensity
  readLightIntensity();

  // DHT11 reading every 2 seconds
  if (currentMillis - previousDHTMillis >= DHT_INTERVAL) {

    previousDHTMillis = currentMillis;

    readDHTSensor();
  }

  // LCD refresh every 500ms
  // No WiFi messages on LCD
  if (currentMillis - previousLCDMillis >= LCD_INTERVAL) {

    previousLCDMillis = currentMillis;

    displayParameters();
  }

  // Serial Monitor every 2 seconds
  if (currentMillis - previousSerialMillis >= SERIAL_INTERVAL) {

    previousSerialMillis = currentMillis;

    printReadings();
  }

  // WiFi reconnection every 30 seconds
  if (!wifiConnected &&
      currentMillis - previousWiFiMillis >= WIFI_RETRY_INTERVAL) {

    previousWiFiMillis = currentMillis;

    wifiConnected = connectWiFi();

    displayParameters();
  }

  // ThingSpeak upload every 20 seconds
  if (currentMillis - previousUploadMillis >= UPLOAD_INTERVAL) {

    previousUploadMillis = currentMillis;

    if (wifiConnected) {

      if (!uploadThingSpeak()) {

        wifiConnected = false;

        previousWiFiMillis = millis();
      }

    } else {

      Serial.println("WiFi unavailable - upload skipped");
    }

    displayParameters();
  }

  delay(50);
}
