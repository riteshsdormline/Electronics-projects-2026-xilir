
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <math.h>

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

  // Display current magnitude as positive.
  return fabs(current);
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
// ESP8266 RESPONSE HELPERS
// ============================================

// Read ESP8266 data until one of the requested tokens appears.
// The complete response is retained for diagnostics.
bool readUntilAny(const char* token1,
                  const char* token2,
                  const char* token3,
                  unsigned long timeout,
                  String &response) {
  response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (esp8266.available()) {
      char c = (char)esp8266.read();
      Serial.write(c);
      response += c;

      if (response.length() > 500) {
        response.remove(0, 250);
      }

      if ((token1 && response.indexOf(token1) >= 0) ||
          (token2 && response.indexOf(token2) >= 0) ||
          (token3 && response.indexOf(token3) >= 0)) {
        return true;
      }
    }
  }
  return false;
}

bool sendAT(const char* command,
            const char* expected,
            unsigned long timeout) {
  while (esp8266.available()) esp8266.read();

  Serial.print(F("\n>> "));
  Serial.println(command);
  esp8266.println(command);

  String response;
  bool found = readUntilAny(expected, "ERROR", "FAIL", timeout, response);

  if (response.indexOf(expected) >= 0) return true;

  Serial.println(F("\nAT command failed or timed out."));
  return false;
}

// Collect unsolicited ESP8266 output for a fixed period.
String collectESP(unsigned long duration) {
  String response = "";
  unsigned long start = millis();

  while (millis() - start < duration) {
    while (esp8266.available()) {
      char c = (char)esp8266.read();
      Serial.write(c);
      response += c;
      if (response.length() > 700) response.remove(0, 350);
    }
  }
  return response;
}

// ============================================
// ESP8266 INITIALIZATION
// ============================================

bool espBegin() {
  esp8266.begin(9600);
  delay(300);

  // This project has already confirmed the ESP-01 responds at 9600.
  if (sendAT("AT", "OK", 2500)) {
    Serial.println(F("\nESP8266 found at 9600 baud."));
    return true;
  }

  Serial.println(F("\nESP8266 did not respond at 9600 baud."));
  Serial.println(F("Not attempting 115200 with UNO SoftwareSerial."));
  return false;
}

// ============================================
// WIFI CONNECTION
// ============================================

bool connectWiFi() {
  Serial.println(F("\nChecking ESP8266..."));

  if (!espBegin()) {
    Serial.println(F("ESP8266 not responding."));
    return false;
  }

  sendAT("ATE0", "OK", 2000);
  if (!sendAT("AT+CWMODE=1", "OK", 3000)) return false;
  if (!sendAT("AT+CIPMUX=0", "OK", 3000)) return false;

  // Check whether the module is already associated.
  String status;
  while (esp8266.available()) esp8266.read();
  esp8266.println("AT+CWJAP?");
  readUntilAny("OK", "ERROR", "FAIL", 3000, status);

  if (status.indexOf(WIFI_SSID) >= 0) {
    Serial.println(F("\nAlready connected to the configured hotspot."));
    return true;
  }

  char command[150];
  snprintf(command, sizeof(command),
           "AT+CWJAP=\"%s\",\"%s\"",
           WIFI_SSID, WIFI_PASSWORD);

  Serial.println(F("\nJoining Wi-Fi hotspot (allow up to 25 seconds)..."));
  while (esp8266.available()) esp8266.read();
  esp8266.println(command);

  String joinResponse;
  bool gotTerminal = readUntilAny("OK", "FAIL", "ERROR",
                                  25000, joinResponse);

  // Some firmware prints WIFI CONNECTED / WIFI GOT IP before final OK.
  if (!gotTerminal || joinResponse.indexOf("OK") < 0) {
    Serial.println(F("\nJoin command did not finish with OK."));
    Serial.println(F("Checking actual association state..."));
  }

  // Verify association instead of trusting a transient WIFI CONNECTED line.
  String verify;
  while (esp8266.available()) esp8266.read();
  esp8266.println("AT+CWJAP?");
  readUntilAny("OK", "ERROR", "FAIL", 4000, verify);

  if (verify.indexOf(WIFI_SSID) >= 0) {
    Serial.println(F("\nWi-Fi verified: connected to project."));
    return true;
  }

  Serial.println(F("\nWi-Fi verification failed."));
  Serial.println(F("Check ESP-01 3.3V supply, hotspot band/security and credentials."));
  return false;
}

// ============================================
// THINGSPEAK UPLOAD
// ============================================

bool uploadThingSpeak() {
  if (String(API_KEY).length() < 10 ||
      String(API_KEY).indexOf("YOUR_") >= 0) {
    Serial.println(F("ThingSpeak Write API key is missing."));
    return false;
  }

  char request[400];
  char solarText[14];
  char currentText[14];
  char batteryText[14];
  char tempText[14];
  char humidityText[14];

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

  // HTTP/1.1 request with exact byte count sent through CIPSEND.
  int requestLength = snprintf(
    request, sizeof(request),
    "GET /update?api_key=%s&field1=%d&field2=%s&field3=%s&field4=%s&field5=%s&field6=%s HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n"
    "User-Agent: Arduino-UNO-ESP01\r\n\r\n",
    API_KEY,
    lightPercentage,
    solarText,
    currentText,
    batteryText,
    tempText,
    humidityText
  );

  if (requestLength <= 0 || requestLength >= (int)sizeof(request)) {
    Serial.println(F("HTTP request length error."));
    return false;
  }

  Serial.println(F("\nStarting ThingSpeak upload..."));

  // Start TCP connection. ESP firmware may report CONNECT then OK.
  while (esp8266.available()) esp8266.read();
  esp8266.println("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80");

  String tcpResponse;
  bool tcpReply = readUntilAny("OK", "ALREADY CONNECTED", "ERROR",
                               12000, tcpResponse);

  if (!tcpReply ||
      (tcpResponse.indexOf("OK") < 0 &&
       tcpResponse.indexOf("ALREADY CONNECTED") < 0)) {
    Serial.println(F("\nTCP connection to ThingSpeak failed."));
    return false;
  }

  char sendCommand[32];
  snprintf(sendCommand, sizeof(sendCommand),
           "AT+CIPSEND=%d", requestLength);

  while (esp8266.available()) esp8266.read();
  esp8266.println(sendCommand);

  String promptResponse;
  if (!readUntilAny(">", "ERROR", "FAIL", 6000, promptResponse) ||
      promptResponse.indexOf(">") < 0) {
    Serial.println(F("\nCIPSEND prompt not received."));
    esp8266.println("AT+CIPCLOSE");
    collectESP(500);
    return false;
  }

  // Send exactly requestLength bytes; do not add another println.
  esp8266.write((const uint8_t*)request, requestLength);

  String sendResponse;
  if (!readUntilAny("SEND OK", "SEND FAIL", "ERROR",
                    10000, sendResponse) ||
      sendResponse.indexOf("SEND OK") < 0) {
    Serial.println(F("\nESP8266 did not confirm SEND OK."));
    esp8266.println("AT+CIPCLOSE");
    collectESP(500);
    return false;
  }

  // SEND OK only confirms transmission. Read the HTTP response body
  // to confirm that ThingSpeak accepted the update and returned an entry ID.
  String httpResponse = collectESP(3500);

  int headerEnd = httpResponse.indexOf("\r\n\r\n");
  if (headerEnd < 0) {
    Serial.println(F("\nNo complete HTTP response received from ThingSpeak."));
    esp8266.println("AT+CIPCLOSE");
    collectESP(500);
    return false;
  }

  String body = httpResponse.substring(headerEnd + 4);
  body.trim();

  // ThingSpeak returns a positive entry number on success, and 0 on failure.
  long entryID = body.toInt();

  if (httpResponse.indexOf("200 OK") >= 0 && entryID > 0) {
    Serial.print(F("\nTHINGSPEAK UPDATE SUCCESS. Entry ID: "));
    Serial.println(entryID);
    esp8266.println("AT+CIPCLOSE");
    collectESP(500);
    return true;
  }

  Serial.println(F("\nThingSpeak did not confirm the update."));
  Serial.print(F("HTTP response body: "));
  Serial.println(body);

  esp8266.println("AT+CIPCLOSE");
  collectESP(500);
  return false;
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
