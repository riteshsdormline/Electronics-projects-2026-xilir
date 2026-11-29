
#include <WiFi.h>
#include <HTTPClient.h>
#include <LiquidCrystal.h>
#include <DHT.h>
#include <string.h>

// ========== WIFI SETTINGS ==========
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ========== THINGSPEAK SETTINGS ==========
const char* API_KEY = "YOUR_THINGSPEAK_WRITE_API_KEY";
const char* THINGSPEAK_URL =
  "http://api.thingspeak.com/update";

// ========== LCD: RS, E, D4, D5, D6, D7 ==========
LiquidCrystal lcd(19, 22, 18, 21, 4, 5);

// ========== DHT11 ==========
#define DHT_PIN 23
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ========== FOUR MOISTURE SENSORS ==========
const int RAIN1_PIN = 32;  // M1
const int RAIN2_PIN = 33;  // M2
const int RAIN3_PIN = 34;  // M3
const int RAIN4_PIN = 35;  // M4

// ========== TWO RELAY MODULES ==========
const int RELAY1_PIN = 25;  // Controls motor for M1 + M2
const int RELAY2_PIN = 26;  // Controls motor for M3 + M4

// Assumes active-LOW relay modules
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

// ========== MOISTURE THRESHOLD ==========
const int MOISTURE_THRESHOLD = 2000;

// ========== UPLOAD INTERVAL ==========
const unsigned long UPLOAD_INTERVAL = 20000;
unsigned long lastUpload = 0;

// Print a full 20-character LCD line
void lcdLine(int row, const char* message) {
  lcd.setCursor(0, row);
  lcd.print(message);

  int len = strlen(message);
  for (int i = len; i < 20; i++) {
    lcd.print(' ');
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lcdLine(0, "IoT Canal System");
  lcdLine(1, "Connecting WiFi...");
  Serial.print("Connecting to WiFi");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected");
    Serial.println(WiFi.localIP());
    lcdLine(1, "WiFi Connected");
  } else {
    Serial.println("WiFi connection failed");
    lcdLine(1, "WiFi Failed");
  }

  delay(1000);
}

void setup() {
  Serial.begin(115200);

  lcd.begin(20, 4);
  lcd.clear();

  dht.begin();
  analogReadResolution(12);  // ESP32 ADC readings: 0-4095

  // Configure relay outputs and keep motors OFF at startup
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, RELAY_OFF);
  digitalWrite(RELAY2_PIN, RELAY_OFF);

  lcdLine(0, "IoT Canal System");
  lcdLine(1, "Four Moisture Sensors");
  lcdLine(2, "DHT11 Starting...");
  lcdLine(3, "Please wait");
  delay(1500);

  connectWiFi();
}

void loop() {
  // Read all four moisture sensors independently
  int rain1 = analogRead(RAIN1_PIN);  // M1
  int rain2 = analogRead(RAIN2_PIN);  // M2
  int rain3 = analogRead(RAIN3_PIN);  // M3
  int rain4 = analogRead(RAIN4_PIN);  // M4

  // Read DHT11
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // ========== RELAY 1: M1 + M2 ==========
  // ON if either sensor is >= 2000
  bool relay1Needed =
      (rain1 >= MOISTURE_THRESHOLD) ||
      (rain2 >= MOISTURE_THRESHOLD);

  digitalWrite(
      RELAY1_PIN,
      relay1Needed ? RELAY_ON : RELAY_OFF
  );

  // ========== RELAY 2: M3 + M4 ==========
  // ON if either sensor is >= 2000
  bool relay2Needed =
      (rain3 >= MOISTURE_THRESHOLD) ||
      (rain4 >= MOISTURE_THRESHOLD);

  digitalWrite(
      RELAY2_PIN,
      relay2Needed ? RELAY_ON : RELAY_OFF
  );

  // ========== LCD DISPLAY ==========
  char line[21];

  snprintf(line, sizeof(line), "M1:%4d M2:%4d",
           rain1, rain2);
  lcdLine(0, line);

  snprintf(line, sizeof(line), "M3:%4d M4:%4d",
           rain3, rain4);
  lcdLine(1, line);

  if (isnan(humidity) || isnan(temperature)) {
    lcdLine(2, "DHT11 read error");
    lcdLine(3, "Check DHT wiring");
  } else {
    snprintf(line, sizeof(line), "Humidity: %5.1f%%",
             humidity);
    lcdLine(2, line);

    snprintf(line, sizeof(line), "Temperature: %4.1f C",
             temperature);
    lcdLine(3, line);
  }

  // ========== SERIAL MONITOR ==========
  Serial.println("\n--- IoT Canal System ---");
  Serial.printf("M1: %d\n", rain1);
  Serial.printf("M2: %d\n", rain2);
  Serial.printf("M3: %d\n", rain3);
  Serial.printf("M4: %d\n", rain4);

  Serial.printf("Relay 1 (M1 + M2): %s\n",
                relay1Needed ? "ON" : "OFF");

  Serial.printf("Relay 2 (M3 + M4): %s\n",
                relay2Needed ? "ON" : "OFF");

  if (!isnan(humidity) && !isnan(temperature)) {
    Serial.printf("Humidity: %.1f%%\n", humidity);
    Serial.printf("Temperature: %.1f C\n", temperature);
  }

  // ========== THINGSPEAK UPLOAD ==========
  if (lastUpload == 0 ||
      millis() - lastUpload >= UPLOAD_INTERVAL) {

    lastUpload = millis();

    if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
    }

    if (WiFi.status() == WL_CONNECTED &&
        !isnan(humidity) && !isnan(temperature)) {

      WiFiClient client;
      HTTPClient http;

      String url = String(THINGSPEAK_URL);
      url += "?api_key=" + String(API_KEY);

      // Existing ThingSpeak field mapping preserved
      url += "&field1=" + String(humidity, 1);
      url += "&field2=" + String(temperature, 1);
      url += "&field3=" + String(rain1);
      url += "&field4=" + String(rain2);
      url += "&field5=" + String(rain3);
      url += "&field6=" + String(rain4);

      http.setTimeout(8000);

      if (http.begin(client, url)) {
        int httpCode = http.GET();

        if (httpCode > 0) {
          String response = http.getString();
          Serial.print("ThingSpeak response: ");
          Serial.println(response);

          if (httpCode == HTTP_CODE_OK &&
              response.toInt() > 0) {
            Serial.println("Upload successful");
          } else {
            Serial.println("Upload not accepted");
          }
        } else {
          Serial.print("HTTP error: ");
          Serial.println(http.errorToString(httpCode));
        }

        http.end();
      }

    } else {
      Serial.println(
        "Upload skipped: WiFi disconnected or DHT11 error");
    }
  }

  delay(2000);
}
