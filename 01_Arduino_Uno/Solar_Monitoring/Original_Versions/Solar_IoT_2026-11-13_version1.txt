
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ==========================================
// IOT SOLAR PANEL PARAMETERS MONITORING
// Arduino UNO + ESP8266 ESP-01
// ==========================================

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP-01: Arduino RX, TX
SoftwareSerial esp(2, 3);

// DHT11 on analog pin A3 used as digital pin
#define DHTPIN A3
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ==========================================
// SENSOR PINS
// ==========================================

#define LDR_PIN A0
#define CURRENT_PIN A1
#define SOLAR_VOLTAGE_PIN A2

// ==========================================
// WIFI SETTINGS
// ==========================================

const char WIFI_SSID[] = "project";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// ==========================================
// THINGSPEAK SETTINGS
// ==========================================

const char WRITE_API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ==========================================
// CALIBRATION
// ==========================================

// Measure actual Arduino 5V pin voltage
const float ADC_REFERENCE = 5.00;

// Equal 10k + 10k divider
// WARNING: NOT SAFE FOR YOUR PREVIOUSLY
// SPECIFIED 18V NOMINAL SOLAR PANEL.
const float VOLTAGE_DIVIDER_RATIO = 2.00;

// ACS712 20A
const float ACS_SENSITIVITY = 0.100;

// Current sensor zero offset
float currentZeroADC = 512.0;

// ==========================================
// SENSOR VARIABLES
// ==========================================

int lightValue = 0;

float currentValue = 0;
float solarVoltage = 0;

float temperature = NAN;
float humidity = NAN;

// ==========================================
// TIMERS
// ==========================================

unsigned long lastUpload = 0;
unsigned long lastDHTRead = 0;

const unsigned long UPLOAD_INTERVAL = 20000;
const unsigned long DHT_INTERVAL = 2000;

// ==========================================
// ESP RESPONSE FUNCTION
// ==========================================

bool waitForToken(const char *token,
                  unsigned long timeout) {

  char buffer[100] = {0};
  int index = 0;

  unsigned long start = millis();

  while (millis() - start < timeout) {

    while (esp.available()) {

      char c = esp.read();

      if (index < 98) {
        buffer[index++] = c;
      }
      else {
        memmove(buffer, buffer + 1, 98);
        buffer[98] = c;
      }

      buffer[index] = '\0';

      if (strstr(buffer, token) != NULL) {
        return true;
      }
    }
  }

  return false;
}

// ==========================================
// SEND AT COMMAND
// ==========================================

bool sendAT(const char *command,
            const char *expected,
            unsigned long timeout) {

  while (esp.available()) {
    esp.read();
  }

  esp.println(command);

  return waitForToken(expected, timeout);
}

// ==========================================
// WIFI CONNECTION
// ==========================================

bool connectWiFi() {

  lcd.clear();
  lcd.print("Connecting WiFi");

  if (!sendAT("AT", "OK", 3000)) {
    return false;
  }

  sendAT("ATE0", "OK", 3000);

  if (!sendAT("AT+CWMODE=1", "OK", 3000)) {
    return false;
  }

  char command[150];

  snprintf(command, sizeof(command),
           "AT+CWJAP=\"%s\",\"%s\"",
           WIFI_SSID, WIFI_PASSWORD);

  if (!sendAT(command, "OK", 30000)) {
    return false;
  }

  sendAT("AT+CIPMUX=0", "OK", 3000);

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(1000);

  return true;
}

// ==========================================
// ACS712 CALIBRATION
// Keep current at ZERO during calibration
// ==========================================

void calibrateCurrent() {

  lcd.clear();
  lcd.print("Current Calib.");

  lcd.setCursor(0, 1);
  lcd.print("No current flow");

  delay(2500);

  long total = 0;

  for (int i = 0; i < 500; i++) {
    total += analogRead(CURRENT_PIN);
    delay(2);
  }

  currentZeroADC = total / 500.0;
}

// ==========================================
// READ LDR
// ==========================================

void readLDR() {

  long total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(LDR_PIN);
  }

  lightValue = total / 10;
}

// ==========================================
// READ CURRENT SENSOR
// Independent ACS712 measurement
// ==========================================

float readCurrent() {

  long total = 0;

  for (int i = 0; i < 100; i++) {
    total += analogRead(CURRENT_PIN);
  }

  float adc = total / 100.0;

  float difference = fabs(adc - currentZeroADC);

  float sensorVoltage =
      difference * ADC_REFERENCE / 1023.0;

  float current =
      sensorVoltage / ACS_SENSITIVITY;

  if (current < 0.05) {
    current = 0;
  }

  return current;
}

// ==========================================
// READ SOLAR PANEL VOLTAGE
// ==========================================

float readSolarVoltage() {

  long total = 0;

  for (int i = 0; i < 20; i++) {
    total += analogRead(SOLAR_VOLTAGE_PIN);
    delay(2);
  }

  float adc = total / 20.0;

  float inputVoltage =
      adc * ADC_REFERENCE / 1023.0;

  return inputVoltage * VOLTAGE_DIVIDER_RATIO;
}

// ==========================================
// READ DHT11
// ==========================================

void readDHT() {

  if (millis() - lastDHTRead >= DHT_INTERVAL) {

    lastDHTRead = millis();

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (!isnan(h) && !isnan(t)) {
      humidity = h;
      temperature = t;
    }
  }
}

// ==========================================
// READ ALL SENSORS
// ==========================================

void readAllSensors() {

  readLDR();

  currentValue = readCurrent();

  solarVoltage = readSolarVoltage();

  readDHT();
}

// ==========================================
// LCD DISPLAY - SINGLE SCREEN
// ==========================================

void displayLCD() {

  char voltageText[9];
  char currentText[9];

  dtostrf(solarVoltage, 4, 1, voltageText);
  dtostrf(currentValue, 4, 2, currentText);

  char line1[17];
  char line2[17];

  snprintf(line1, sizeof(line1),
           "L:%d V:%s",
           lightValue,
           voltageText);

  char tempText[5];
  char humText[5];

  if (isnan(temperature)) {
    strcpy(tempText, "--");
  } else {
    dtostrf(temperature, 2, 0, tempText);
  }

  if (isnan(humidity)) {
    strcpy(humText, "--");
  } else {
    dtostrf(humidity, 2, 0, humText);
  }

  snprintf(line2, sizeof(line2),
           "I:%s T:%s H:%s",
           currentText,
           tempText,
           humText);

  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// ==========================================
// THINGSPEAK UPLOAD
//
// Field 1 = LDR
// Field 2 = Current
// Field 3 = Solar Voltage
// Field 4 = Temperature
// Field 5 = Humidity
// ==========================================

bool uploadThingSpeak() {

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 reading invalid");
    return false;
  }

  char currentText[12];
  char voltageText[12];
  char tempText[12];
  char humText[12];

  dtostrf(currentValue, 1, 3, currentText);
  dtostrf(solarVoltage, 1, 2, voltageText);
  dtostrf(temperature, 1, 1, tempText);
  dtostrf(humidity, 1, 1, humText);

  char request[350];

  snprintf(request, sizeof(request),

    "GET /update?api_key=%s&field1=%d&field2=%s&field3=%s&field4=%s&field5=%s HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n"
    "\r\n",

    WRITE_API_KEY,
    lightValue,
    currentText,
    voltageText,
    tempText,
    humText
  );

  // Connect to ThingSpeak
  if (!sendAT(
      "AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80",
      "OK", 12000)) {

    Serial.println("TCP connection failed");
    return false;
  }

  // Send request length
  char command[30];

  snprintf(command, sizeof(command),
           "AT+CIPSEND=%d",
           (int)strlen(request));

  if (!sendAT(command, ">", 6000)) {

    Serial.println("CIPSEND failed");

    sendAT("AT+CIPCLOSE", "OK", 2000);

    return false;
  }

  // Transmit HTTP request
  esp.print(request);

  // Wait for HTTP response
  char response[400] = {0};
  int index = 0;

  unsigned long start = millis();

  while (millis() - start < 8000) {

    while (esp.available()) {

      char c = esp.read();

      if (index < sizeof(response) - 1) {
        response[index++] = c;
        response[index] = '\0';
      }
    }

    if (strstr(response, "SEND OK") != NULL &&
        strstr(response, "+IPD,") != NULL &&
        strstr(response, "CLOSED") != NULL) {
      break;
    }
  }

  sendAT("AT+CIPCLOSE", "OK", 2000);

  Serial.println(response);

  // ThingSpeak returns an entry ID.
  // Positive ID = accepted update.
  char *body = strstr(response, "\r\n\r\n");

  if (body != NULL) {

    int entryID = atoi(body + 4);

    if (entryID > 0) {
      Serial.print("ThingSpeak entry ID: ");
      Serial.println(entryID);
      return true;
    }
  }

  Serial.println("ThingSpeak update not confirmed");

  return false;
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(9600);

  esp.begin(9600);

  lcd.begin(16, 2);

  dht.begin();

  lcd.clear();
  lcd.print("SOLAR MONITOR");

  lcd.setCursor(0, 1);
  lcd.print("Initializing");

  delay(2000);

  calibrateCurrent();

  connectWiFi();

  lastDHTRead = millis() - DHT_INTERVAL;

  lcd.clear();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  readAllSensors();

  displayLCD();

  if (millis() - lastUpload >= UPLOAD_INTERVAL) {

    lastUpload = millis();

    Serial.println("Uploading sensor data");

    bool result = uploadThingSpeak();

    if (result) {
      Serial.println("Upload successful");
    } else {
      Serial.println("Upload failed");
    }
  }

  delay(500);
}
