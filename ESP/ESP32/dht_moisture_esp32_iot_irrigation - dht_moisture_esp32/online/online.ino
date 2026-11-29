
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <DHT.h>
#include <math.h>

// ===== Wi-Fi hotspot =====
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ===== ThingSpeak Write API Key =====
const char* WRITE_API_KEY = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ===== Sensor pins =====
#define DHT_PIN 23
#define DHT_TYPE DHT11
#define MOISTURE_PIN 34

DHT dht(DHT_PIN, DHT_TYPE);
hd44780_I2Cexp lcd;

// ===== Soil calibration =====
const int DRY_VALUE = 3000;
const int WET_VALUE = 1400;

// ===== Intervals =====
const unsigned long SENSOR_INTERVAL = 3000;
const unsigned long LCD_INTERVAL = 3000;
const unsigned long UPLOAD_INTERVAL = 20000;
const unsigned long WIFI_RETRY_INTERVAL = 10000;

unsigned long lastSensorRead = 0;
unsigned long lastLCDUpdate = 0;
unsigned long lastUpload = 0;
unsigned long lastWiFiRetry = 0;

float temperature = NAN;
float humidity = NAN;

int rawMoisture = 0;
int moisturePercent = 0;
int screenPage = 0;

bool lcdReady = false;

// ===== LCD line helper =====
void printLCDLine(int row, String message) {
  if (!lcdReady) return;

  if (message.length() > 16) {
    message = message.substring(0, 16);
  }

  lcd.setCursor(0, row);
  lcd.print(message);

  for (int i = message.length(); i < 16; i++) {
    lcd.print(' ');
  }
}

// ===== Start Wi-Fi connection =====
void startWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("Starting Wi-Fi connection...");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lastWiFiRetry = millis();
}

// ===== Check Wi-Fi without blocking =====
void maintainWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long now = millis();

  if (now - lastWiFiRetry >= WIFI_RETRY_INTERVAL) {
    Serial.println("Retrying hotspot connection...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWiFiRetry = now;
  }
}

// ===== Read sensors =====
void readSensors() {
  float newTemperature = dht.readTemperature();
  float newHumidity = dht.readHumidity();

  if (!isnan(newTemperature) && !isnan(newHumidity)) {
    temperature = newTemperature;
    humidity = newHumidity;
  } else {
    Serial.println("DHT11 read failed; retaining last valid reading.");
  }

  uint32_t total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(MOISTURE_PIN);
    delay(10);
  }

  rawMoisture = total / 10;

  if (DRY_VALUE != WET_VALUE) {
    float percent =
      100.0f * (DRY_VALUE - rawMoisture) /
      (DRY_VALUE - WET_VALUE);

    moisturePercent = constrain((int)(percent + 0.5f), 0, 100);
  }

  Serial.println("\n--- Sensor readings ---");
  Serial.printf("Raw moisture: %d\n", rawMoisture);
  Serial.printf("Soil moisture: %d%%\n", moisturePercent);

  if (!isnan(temperature) && !isnan(humidity)) {
    Serial.printf("Temperature: %.1f C\n", temperature);
    Serial.printf("Humidity: %.1f%%\n", humidity);
  } else {
    Serial.println("No valid DHT11 reading yet.");
  }
}

// ===== Update LCD =====
void updateLCD() {
  if (!lcdReady) return;

  if (screenPage == 0) {

    String tempLine = "Temp: ";

    if (isnan(temperature)) {
      tempLine += "Sensor Error";
    } else {
      tempLine += String(temperature, 1);
      tempLine += (char)223;
      tempLine += "C";
    }

    String humidityLine = "Humidity: ";

    if (isnan(humidity)) {
      humidityLine += "Error";
    } else {
      humidityLine += String(humidity, 0);
      humidityLine += "%";
    }

    printLCDLine(0, tempLine);
    printLCDLine(1, humidityLine);

  } else {

    printLCDLine(0, "Soil: " +
                    String(moisturePercent) + "%");

    String status = (WiFi.status() == WL_CONNECTED)
                      ? "WiFi OK" : "Offline";

    printLCDLine(1, "Raw:" +
                    String(rawMoisture) + " " + status);
  }
}

// ===== Upload to ThingSpeak =====
void uploadThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Upload skipped: Wi-Fi disconnected.");
    return;
  }

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Upload skipped: no valid DHT11 readings.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(8000);

  String url = "https://api.thingspeak.com/update?api_key=";
  url += WRITE_API_KEY;
  url += "&field1=" + String(temperature, 1);
  url += "&field2=" + String(humidity, 1);
  url += "&field3=" + String(moisturePercent);

  Serial.println("Connecting to ThingSpeak...");

  if (!http.begin(client, url)) {
    Serial.println("HTTP initialization failed.");
    return;
  }

  int httpCode = http.GET();

  if (httpCode > 0) {
    String response = http.getString();
    response.trim();

    Serial.printf("HTTP status: %d\n", httpCode);
    Serial.printf("ThingSpeak entry ID: %s\n",
                  response.c_str());

    long entryID = response.toInt();

    if (httpCode == HTTP_CODE_OK && entryID > 0) {
      Serial.println("Upload successful!");
    } else if (httpCode == HTTP_CODE_OK && entryID == 0) {
      Serial.println("Upload rejected. Check write API key,");
      Serial.println("channel settings and update interval.");
    } else {
      Serial.println("ThingSpeak returned an HTTP error.");
    }
  } else {
    Serial.printf("HTTPS request failed: %s\n",
                  http.errorToString(httpCode).c_str());
  }

  http.end();
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\nPlant Monitor starting...");

  // ===== Initialize 16x2 I2C LCD =====
  Wire.begin(21, 22);

  int lcdStatus = lcd.begin(16, 2);

  if (lcdStatus == 0) {
    lcdReady = true;
    lcd.backlight();

    printLCDLine(0, "Plant Monitor");
    printLCDLine(1, "Starting...");
  } else {
    Serial.printf("LCD init failed. Status: %d\n", lcdStatus);
    Serial.println("Continuing without LCD.");
  }

  dht.begin();
  analogReadResolution(12);

  startWiFi();

  readSensors();
  updateLCD();

  unsigned long now = millis();

  lastSensorRead = now;
  lastLCDUpdate = now;
  lastUpload = now;
}

// ===== Main loop =====
void loop() {
  unsigned long now = millis();

  maintainWiFi();

  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = now;
    readSensors();
  }

  if (now - lastLCDUpdate >= LCD_INTERVAL) {
    lastLCDUpdate = now;
    screenPage = 1 - screenPage;
    updateLCD();
  }

  if (now - lastUpload >= UPLOAD_INTERVAL) {
    lastUpload = now;
    uploadThingSpeak();
  }

  delay(20);
}
