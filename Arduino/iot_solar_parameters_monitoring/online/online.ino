
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <avr/pgmspace.h>
#include <string.h>
#include <stdlib.h>

// =============================================
// IOT SOLAR PANEL PARAMETER MONITORING SYSTEM
// ARDUINO UNO + ESP8266 ESP-01 + THINGSPEAK
// =============================================



// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP8266: Arduino RX, Arduino TX
SoftwareSerial esp8266(5, 6);

// =============================================
// SENSOR PINS
// =============================================

#define LDR_PIN A0
#define ACS_PIN A1
#define VOLTAGE_PIN A2
#define DHT_PIN A3
#define BATTERY_PIN A4

#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// =============================================
// WIFI CONFIGURATION
// =============================================

const char WIFI_SSID[] = "YOUR_WIFI_SSID";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

const char API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY";

// =============================================
// CALIBRATION
// =============================================

const float ADC_REFERENCE = 5.00;

// Solar: 10k + 10k divider
const float VOLTAGE_DIVIDER_RATIO = 2.00;

// Battery directly connected to A4
const float BATTERY_DIVIDER_RATIO = 1.00;

// ACS712 20A
const float ACS_SENSITIVITY = 0.100;

// =============================================
// SENSOR VARIABLES
// =============================================

float zeroOffsetVoltage = 2.50;

float solarVoltage = 0;
float solarCurrent = 0;
float batteryVoltage = 0;

float temperature = NAN;
float humidity = NAN;

int lightRaw = 0;
int lightPercentage = 0;

bool wifiConnected = false;

// =============================================
// TIMERS
// =============================================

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

// =============================================
// ACS712 CALIBRATION
// =============================================

void calibrateACS712() {

  long total = 0;

  Serial.println(F("Calibrating ACS712..."));

  for (int i = 0; i < 500; i++) {
    total += analogRead(ACS_PIN);
    delay(2);
  }

  float averageADC = total / 500.0;

  zeroOffsetVoltage =
    (averageADC * ADC_REFERENCE) / 1023.0;

  Serial.print(F("ACS712 offset: "));
  Serial.println(zeroOffsetVoltage, 3);
}

// =============================================
// SOLAR VOLTAGE
// =============================================

float readSolarVoltage() {

  long total = 0;

  for (byte i = 0; i < 10; i++) {
    total += analogRead(VOLTAGE_PIN);
  }

  float averageADC = total / 10.0;

  float sensorVoltage =
    averageADC * ADC_REFERENCE / 1023.0;

  return sensorVoltage * VOLTAGE_DIVIDER_RATIO;
}

// =============================================
// BATTERY VOLTAGE
// =============================================

float readBatteryVoltage() {

  long total = 0;

  for (byte i = 0; i < 10; i++) {
    total += analogRead(BATTERY_PIN);
  }

  float averageADC = total / 10.0;

  float sensorVoltage =
    averageADC * ADC_REFERENCE / 1023.0;

  return sensorVoltage * BATTERY_DIVIDER_RATIO;
}

// =============================================
// ACS712 CURRENT
// =============================================

float readSolarCurrent() {

  long total = 0;

  for (byte i = 0; i < 100; i++) {
    total += analogRead(ACS_PIN);
  }

  float averageADC = total / 100.0;

  float sensorVoltage =
    averageADC * ADC_REFERENCE / 1023.0;

  return (sensorVoltage - zeroOffsetVoltage)
         / ACS_SENSITIVITY;
}

// =============================================
// LDR
// =============================================

int readLightIntensity() {

  lightRaw = analogRead(LDR_PIN);

  lightPercentage =
    map(lightRaw, 0, 1023, 0, 100);

  return constrain(lightPercentage, 0, 100);
}

// =============================================
// DHT11
// =============================================

void readDHTSensor() {

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t)) {
    humidity = h;
    temperature = t;
  }
}

// =============================================
// LCD LINE
// =============================================

void printLCDLine(byte row, const char* text) {

  lcd.setCursor(0, row);

  byte length = strlen(text);

  for (byte i = 0; i < 16; i++) {

    if (i < length) {
      lcd.print(text[i]);
    } else {
      lcd.print(' ');
    }
  }
}

// =============================================
// LCD DISPLAY
// =============================================

void displayParameters() {

  char solarText[8];
  char currentText[8];
  char batteryText[8];

  char line1[17];
  char line2[17];

  dtostrf(solarVoltage, 4, 1, solarText);
  dtostrf(solarCurrent, 3, 1, currentText);
  dtostrf(batteryVoltage, 4, 2, batteryText);

  snprintf_P(
    line1, sizeof(line1),
    PSTR("L%03d S%s I%s"),
    lightPercentage,
    solarText,
    currentText
  );

  if (!isnan(temperature) && !isnan(humidity)) {

    snprintf_P(
      line2, sizeof(line2),
      PSTR("B%s T%02d H%02d"),
      batteryText,
      (int)temperature,
      (int)humidity
    );

  } else {

    snprintf_P(
      line2, sizeof(line2),
      PSTR("B%s T-- H--"),
      batteryText
    );
  }

  printLCDLine(0, line1);
  printLCDLine(1, line2);
}

// =============================================
// ESP RESPONSE CHECKER
// =============================================

bool waitFor(const char* target, unsigned long timeout) {

  char response[32];
  byte index = 0;

  response[0] = '\0';

  unsigned long start = millis();

  while (millis() - start < timeout) {

    while (esp8266.available()) {

      char c = esp8266.read();

      Serial.write(c);

      if (index >= sizeof(response) - 1) {

        memmove(
          response,
          response + 1,
          sizeof(response) - 2
        );

        index--;
      }

      response[index++] = c;
      response[index] = '\0';

      if (strstr(response, target) != NULL) {
        return true;
      }

      if (strstr(response, "ERROR") != NULL ||
          strstr(response, "FAIL") != NULL) {
        return false;
      }
    }
  }

  return false;
}

// =============================================
// SEND AT COMMAND
// =============================================

bool sendAT(
  const char* command,
  const char* expected,
  unsigned long timeout
) {

  while (esp8266.available()) {
    esp8266.read();
  }

  esp8266.println(command);

  return waitFor(expected, timeout);
}

// =============================================
// ESP8266 INITIALIZATION
// =============================================

bool espBegin() {

  esp8266.begin(9600);

  delay(200);

  if (sendAT("AT", "OK", 2000)) {

    Serial.println(F("ESP8266 found at 9600"));
    return true;
  }

  Serial.println(F("Trying 115200 baud"));

  esp8266.begin(115200);
  delay(200);

  esp8266.println("AT+UART_DEF=9600,8,1,0,0");

  delay(500);

  esp8266.begin(9600);
  delay(200);

  if (sendAT("AT", "OK", 2000)) {
    return true;
  }

  return false;
}

// =============================================
// WIFI CONNECTION
// =============================================

bool connectWiFi() {

  Serial.println(F("Checking ESP8266..."));

  if (!espBegin()) {

    Serial.println(F("ESP not responding"));
    return false;
  }

  sendAT("ATE0", "OK", 2000);

  sendAT("AT+CWMODE=1", "OK", 3000);

  sendAT("AT+CIPMUX=0", "OK", 3000);

  char command[100];

  snprintf_P(
    command,
    sizeof(command),
    PSTR("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\""),
    WIFI_SSID,
    WIFI_PASSWORD
  );

  Serial.println(F("Connecting to WiFi..."));

  if (sendAT(command, "WIFI GOT IP", 30000)) {

    Serial.println(F("WiFi connected!"));

    sendAT("AT+CIFSR", "OK", 3000);

    return true;
  }

  Serial.println(F("WiFi connection failed"));

  return false;
}

// =============================================
// READ THINGSPEAK HTTP RESPONSE
// =============================================

bool readThingSpeakResponse() {

  char line[24];

  byte index = 0;

  bool bodyStarted = false;
  bool received = false;

  unsigned long start = millis();
  unsigned long lastData = millis();

  line[0] = '\0';

  Serial.println(F("Waiting for server response..."));

  while (millis() - start < 12000) {

    while (esp8266.available()) {

      char c = esp8266.read();

      Serial.write(c);

      received = true;
      lastData = millis();

      if (c == '\r') {
        continue;
      }

      if (c == '\n') {

        line[index] = '\0';

        if (!bodyStarted) {

          if (index == 0) {
            bodyStarted = true;
          }

        } else {

          int entryID = atoi(line);

          Serial.println();
          Serial.print(F("ThingSpeak Entry ID: "));
          Serial.println(entryID);

          if (entryID > 0) {

            Serial.println(F("UPLOAD SUCCESS!"));
            return true;
          }

          Serial.println(F("UPLOAD REJECTED!"));
          return false;
        }

        index = 0;
        line[0] = '\0';

      } else if (index < sizeof(line) - 1) {

        line[index++] = c;
      }
    }

    if (received && millis() - lastData > 2500) {
      break;
    }
  }

  Serial.println(F("HTTP response timeout"));

  return false;
}

// =============================================
// THINGSPEAK UPLOAD
// =============================================

bool uploadThingSpeak() {

  char request[190];

  char solarText[8];
  char currentText[8];
  char batteryText[8];
  char tempText[8];
  char humidityText[8];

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

  int requestLength = snprintf_P(

    request,
    sizeof(request),

    PSTR(
      "GET /update?api_key=%s"
      "&field1=%d"
      "&field2=%s"
      "&field3=%s"
      "&field4=%s"
      "&field5=%s"
      "&field6=%s HTTP/1.1\r\n"
      "Host: api.thingspeak.com\r\n"
      "Connection: close\r\n\r\n"
    ),

    API_KEY,
    lightPercentage,
    solarText,
    currentText,
    batteryText,
    tempText,
    humidityText
  );

  if (requestLength < 0 ||
      requestLength >= sizeof(request)) {

    Serial.println(F("HTTP request too large"));
    return false;
  }

  Serial.println();
  Serial.println(F("Starting ThingSpeak upload..."));

  // Close previous connection if any
  sendAT("AT+CIPCLOSE", "OK", 1500);

  // TCP connection
  Serial.println(F("Connecting to server..."));

  if (!sendAT(
    "AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80",
    "CONNECT",
    15000
  )) {

    Serial.println(F("TCP connection failed"));

    return false;
  }

  Serial.println(F("TCP connected!"));

  // Prepare send command
  char sendCommand[24];

  snprintf_P(
    sendCommand,
    sizeof(sendCommand),
    PSTR("AT+CIPSEND=%d"),
    requestLength
  );

  // Wait for >
  if (!sendAT(sendCommand, ">", 8000)) {

    Serial.println(F("CIPSEND prompt failed"));

    sendAT("AT+CIPCLOSE", "OK", 2000);

    return false;
  }

  Serial.println(F("Sending HTTP request..."));

  // Send HTTP request
  esp8266.print(request);

  // Wait for SEND OK
  if (!waitFor("SEND OK", 12000)) {

    Serial.println(F("HTTP transmission failed"));

    sendAT("AT+CIPCLOSE", "OK", 2000);

    return false;
  }

  Serial.println(F("HTTP request transmitted"));

  // Check actual ThingSpeak response
  bool success = readThingSpeakResponse();

  sendAT("AT+CIPCLOSE", "OK", 2000);

  return success;
}

// =============================================
// SERIAL MONITOR READINGS
// =============================================

void printReadings() {

  Serial.println();
  Serial.println(F("============================"));

  Serial.print(F("Light: "));
  Serial.print(lightPercentage);
  Serial.println(F("%"));

  Serial.print(F("Solar Voltage: "));
  Serial.print(solarVoltage, 2);
  Serial.println(F(" V"));

  Serial.print(F("Solar Current: "));
  Serial.print(solarCurrent, 2);
  Serial.println(F(" A"));

  Serial.print(F("Battery Voltage: "));
  Serial.print(batteryVoltage, 2);
  Serial.println(F(" V"));

  Serial.print(F("Temperature: "));
  Serial.print(temperature);
  Serial.println(F(" C"));

  Serial.print(F("Humidity: "));
  Serial.print(humidity);
  Serial.println(F(" %"));

  Serial.print(F("WiFi: "));
  Serial.println(
    wifiConnected ? F("CONNECTED") : F("DISCONNECTED")
  );

  Serial.println(F("============================"));
}

// =============================================
// SETUP
// =============================================

void setup() {

  Serial.begin(9600);

  lcd.begin(16, 2);

  dht.begin();

  lcd.clear();

  printLCDLine(0, "IOT SOLAR PANEL");
  printLCDLine(1, "MONITOR SYSTEM");

  delay(2000);

  // ACS712 calibration
  calibrateACS712();

  Serial.println(F("ACS712 calibration complete"));

  // Initial readings
  solarVoltage = readSolarVoltage();

  solarCurrent = readSolarCurrent();

  batteryVoltage = readBatteryVoltage();

  readLightIntensity();

  readDHTSensor();

  lcd.clear();

  displayParameters();

  // Connect WiFi
  previousWiFiMillis = millis();

  wifiConnected = connectWiFi();

  displayParameters();

  // First upload immediately
  previousUploadMillis = millis() - UPLOAD_INTERVAL;

  previousDHTMillis = millis();
  previousLCDMillis = millis();
  previousSerialMillis = millis();
}

// =============================================
// MAIN LOOP
// =============================================

void loop() {

  unsigned long currentMillis = millis();

  // Read sensors
  solarVoltage = readSolarVoltage();

  solarCurrent = readSolarCurrent();

  batteryVoltage = readBatteryVoltage();

  readLightIntensity();

  // DHT11
  if (currentMillis - previousDHTMillis >= DHT_INTERVAL) {

    previousDHTMillis = currentMillis;

    readDHTSensor();
  }

  // LCD
  if (currentMillis - previousLCDMillis >= LCD_INTERVAL) {

    previousLCDMillis = currentMillis;

    displayParameters();
  }

  // Serial Monitor
  if (currentMillis - previousSerialMillis >= SERIAL_INTERVAL) {

    previousSerialMillis = currentMillis;

    printReadings();
  }

  // WiFi reconnection
  if (!wifiConnected &&
      currentMillis - previousWiFiMillis >= WIFI_RETRY_INTERVAL) {

    previousWiFiMillis = currentMillis;

    wifiConnected = connectWiFi();

    displayParameters();
  }

  // ThingSpeak upload
  if (currentMillis - previousUploadMillis >= UPLOAD_INTERVAL) {

    previousUploadMillis = currentMillis;

    if (wifiConnected) {

      if (!uploadThingSpeak()) {

        Serial.println(F("Upload unsuccessful"));

        // Recheck WiFi
        wifiConnected = sendAT("AT+CWJAP?", "OK", 5000);

        if (!wifiConnected) {
          previousWiFiMillis = millis();
        }
      }

    } else {

      Serial.println(F("WiFi unavailable - upload skipped"));
    }

    displayParameters();
  }

  delay(50);
}
