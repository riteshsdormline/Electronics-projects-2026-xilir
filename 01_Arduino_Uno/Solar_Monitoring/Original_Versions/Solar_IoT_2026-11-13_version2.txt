
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ==========================================
// IOT SOLAR PANEL PARAMETERS MONITORING
// ==========================================

LiquidCrystal lcd(7, 8, 9, 10, 11, 12);
SoftwareSerial esp(2, 3);

#define DHTPIN A3
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define LDR_PIN A0
#define CURRENT_PIN A1
#define VOLTAGE_PIN A2

// ==========================================
// WIFI SETTINGS
// ==========================================

const char WIFI_SSID[] = "project";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

const char WRITE_API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ==========================================
// CALIBRATION
// ==========================================

const float ADC_REFERENCE = 5.00;

// 47K top + 10K bottom
const float VOLTAGE_RATIO = 5.70;

// ACS712 20A
const float ACS_SENSITIVITY = 0.100;

float currentZeroADC = 512.0;

// ==========================================
// SENSOR VALUES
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
unsigned long lastDHT = 0;
unsigned long lastWiFiAttempt = 0;

const unsigned long UPLOAD_INTERVAL = 20000;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long WIFI_RETRY_INTERVAL = 30000;

bool wifiConnected = false;

// ==========================================
// ESP RESPONSE READER
// ==========================================

void readESPResponse(char *buffer,
                     int size,
                     unsigned long timeout,
                     unsigned long quietTime) {

  int index = 0;

  unsigned long start = millis();
  unsigned long lastData = millis();

  buffer[0] = '\0';

  while (millis() - start < timeout) {

    while (esp.available()) {

      char c = esp.read();

      if (index < size - 1) {
        buffer[index++] = c;
        buffer[index] = '\0';
      }

      lastData = millis();
    }

    if (index > 0 &&
        millis() - lastData >= quietTime) {
      break;
    }
  }

  if (index > 0) {
    Serial.print("ESP: ");
    Serial.println(buffer);
  }
}

// ==========================================
// SEND AT COMMAND
// ==========================================

void sendAT(const char *command,
            char *response,
            int responseSize,
            unsigned long timeout,
            unsigned long quietTime) {

  while (esp.available()) {
    esp.read();
  }

  Serial.print("AT COMMAND: ");
  Serial.println(command);

  esp.println(command);

  readESPResponse(response,
                  responseSize,
                  timeout,
                  quietTime);
}

// ==========================================
// CHECK ESP RESPONSE
// ==========================================

bool responseOK(const char *response) {

  if (strstr(response, "ERROR") != NULL ||
      strstr(response, "FAIL") != NULL) {
    return false;
  }

  return strstr(response, "OK") != NULL;
}

// ==========================================
// WIFI CONNECTION
// ==========================================

bool connectWiFi() {

  char response[350];
  char command[150];

  lcd.clear();
  lcd.print("Checking ESP...");

  sendAT("AT", response, sizeof(response), 3000, 500);

  if (!responseOK(response)) {

    Serial.println("ESP NOT RESPONDING");
    return false;
  }

  sendAT("ATE0", response, sizeof(response), 3000, 500);

  sendAT("AT+CWMODE=1",
         response, sizeof(response), 3000, 500);

  sendAT("AT+CIPMUX=0",
         response, sizeof(response), 3000, 500);

  lcd.clear();
  lcd.print("Connecting WiFi");

  snprintf(command, sizeof(command),
           "AT+CWJAP=\"%s\",\"%s\"",
           WIFI_SSID, WIFI_PASSWORD);

  sendAT(command,
         response,
         sizeof(response),
         35000,
         2000);

  if (strstr(response, "WIFI GOT IP") != NULL ||
      responseOK(response)) {

    Serial.println("WIFI CONNECTED");

    sendAT("AT+CIFSR",
           response, sizeof(response), 4000, 500);

    lcd.clear();
    lcd.print("WiFi Connected");
    delay(1000);

    return true;
  }

  Serial.println("WIFI CONNECTION FAILED");

  // Scan nearby networks for diagnostics
  sendAT("AT+CWLAP",
         response, sizeof(response), 15000, 1000);

  lcd.clear();
  lcd.print("WiFi Failed");

  return false;
}

// ==========================================
// SILENT CURRENT CALIBRATION
// ==========================================

void calibrateCurrent() {

  long total = 0;

  // No LCD calibration message
  // Keep current at zero during calibration

  for (int i = 0; i < 500; i++) {

    total += analogRead(CURRENT_PIN);

    delay(2);
  }

  currentZeroADC = total / 500.0;

  Serial.print("Current zero ADC: ");
  Serial.println(currentZeroADC);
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
// READ CURRENT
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
// READ SOLAR VOLTAGE
// ==========================================

float readSolarVoltage() {

  long total = 0;

  for (int i = 0; i < 20; i++) {

    total += analogRead(VOLTAGE_PIN);

    delay(2);
  }

  float adc = total / 20.0;

  float inputVoltage =
      adc * ADC_REFERENCE / 1023.0;

  return inputVoltage * VOLTAGE_RATIO;
}

// ==========================================
// READ DHT11
// ==========================================

void readDHT() {

  if (millis() - lastDHT >= DHT_INTERVAL) {

    lastDHT = millis();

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
// LCD DISPLAY
// ==========================================

void displayLCD() {

  char line1[17];
  char line2[17];

  char voltageText[8];
  char currentText[8];
  char tempText[5];
  char humText[5];

  dtostrf(solarVoltage, 4, 1, voltageText);
  dtostrf(currentValue, 4, 2, currentText);

  if (isnan(temperature)) {
    strcpy(tempText, "--");
  }
  else {
    dtostrf(temperature, 2, 0, tempText);
  }

  if (isnan(humidity)) {
    strcpy(humText, "--");
  }
  else {
    dtostrf(humidity, 2, 0, humText);
  }

  snprintf(line1, sizeof(line1),
           "L:%d V:%s",
           lightValue, voltageText);

  snprintf(line2, sizeof(line2),
           "I:%s T:%s H:%s",
           currentText, tempText, humText);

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
// ==========================================

bool uploadThingSpeak() {

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Invalid DHT reading");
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
  char response[500];
  char command[30];

  snprintf(request, sizeof(request),

    "GET /update?api_key=%s&field1=%d&field2=%s&field3=%s&field4=%s&field5=%s HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n\r\n",

    WRITE_API_KEY,
    lightValue,
    currentText,
    voltageText,
    tempText,
    humText
  );

  // TCP connection
  sendAT("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80",
         response, sizeof(response), 12000, 800);

  if (strstr(response, "ERROR") != NULL ||
      strstr(response, "FAIL") != NULL) {

    Serial.println("TCP FAILED");
    return false;
  }

  // Request length
  snprintf(command, sizeof(command),
           "AT+CIPSEND=%d",
           (int)strlen(request));

  sendAT(command, response, sizeof(response), 6000, 500);

  if (strstr(response, ">") == NULL) {

    Serial.println("CIPSEND FAILED");

    sendAT("AT+CIPCLOSE",
           response, sizeof(response), 2000, 300);

    return false;
  }

  // Send HTTP request
  esp.print(request);

  readESPResponse(response,
                  sizeof(response),
                  8000,
                  1200);

  // Close connection
  sendAT("AT+CIPCLOSE",
         command, sizeof(command), 2000, 300);

  // Find HTTP response body
  char *body = strstr(response, "\r\n\r\n");

  if (body != NULL) {

    int entryID = atoi(body + 4);

    if (entryID > 0) {

      Serial.print("ThingSpeak Entry ID: ");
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

  Serial.begin(115200);
  esp.begin(9600);

  lcd.begin(16, 2);

  dht.begin();

  lcd.clear();
  lcd.print("SOLAR MONITOR");

  lcd.setCursor(0, 1);
  lcd.print("Initializing");

  delay(1500);

  calibrateCurrent();

  lcd.clear();

  lastDHT = millis() - DHT_INTERVAL;
  lastWiFiAttempt = millis() - WIFI_RETRY_INTERVAL;
  lastUpload = millis();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  // Read sensors even without WiFi
  readAllSensors();

  // Always refresh LCD
  displayLCD();

  // Retry WiFi every 30 seconds
  if (!wifiConnected &&
      millis() - lastWiFiAttempt >= WIFI_RETRY_INTERVAL) {

    lastWiFiAttempt = millis();

    wifiConnected = connectWiFi();
  }

  // Upload sensor readings
  if (wifiConnected &&
      millis() - lastUpload >= UPLOAD_INTERVAL) {

    lastUpload = millis();

    Serial.println("Uploading ThingSpeak...");

    if (uploadThingSpeak()) {

      Serial.println("Upload successful");

    } else {

      Serial.println("Upload failed");

      wifiConnected = false;
    }
  }

  delay(300);
}
