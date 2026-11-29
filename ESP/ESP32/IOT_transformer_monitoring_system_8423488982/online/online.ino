
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LiquidCrystal.h>
#include <DHT.h>

// ========== WIFI ==========
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ========== THINGSPEAK ==========
const char* WRITE_API_KEY = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ========== LCD 20x4 ==========
// Preserve your existing pin order.
LiquidCrystal lcd(19, 22, 18, 21, 4, 5);

// ========== DHT11 ==========
#define DHT_PIN 23
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ========== SENSOR PINS ==========
#define TRIG_PIN 13
#define ECHO_PIN 14
#define MQ3_PIN 34
#define VOLTAGE_PIN 35
#define RELAY_PIN 26
#define BUZZER_PIN 27

// Adjust after checking your actual modules.
const bool RELAY_ACTIVE_LOW = true;

// Example distance alarm threshold.
const float DISTANCE_ALARM_CM = 20.0;

// Example voltage-sensor module scaling ratio.
// Verify and calibrate for YOUR module before relying on it.
const float VOLTAGE_FACTOR = 5.0;

// Set to false if your buzzer module is active-low.
const bool BUZZER_ACTIVE_HIGH = true;

// ========== VARIABLES ==========
float temperatureC = NAN;
float humidity = NAN;
float distanceCm = NAN;
float measuredVoltage = NAN;
int mq3Raw = 0;

bool relayOn = false;
bool buzzerOn = false;

unsigned long lastUpload = 0;
unsigned long lastDisplay = 0;
uint8_t displayPage = 0;

// ========== RELAY CONTROL ==========
void setRelay(bool on) {
  relayOn = on;

  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
}

// ========== BUZZER CONTROL ==========
void setBuzzer(bool on) {
  buzzerOn = on;

  digitalWrite(
    BUZZER_PIN,
    on == BUZZER_ACTIVE_HIGH ? HIGH : LOW
  );
}

// ========== DISTANCE ==========
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return NAN;
  }

  return duration * 0.0343f / 2.0f;
}

// ========== WIFI ==========
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi...");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
  }

  lcd.setCursor(0, 1);

  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WiFi connected");
  } else {
    lcd.print("WiFi unavailable");
  }
}

// ========== READ SENSORS ==========
void readSensors() {
  temperatureC = dht.readTemperature();
  humidity = dht.readHumidity();

  distanceCm = readDistance();

  mq3Raw = analogRead(MQ3_PIN);

  // Read the ESP32 ADC voltage, then apply
  // your voltage sensor module's scaling ratio.
  float adcVoltage = analogReadMilliVolts(VOLTAGE_PIN)
                     / 1000.0f;

  measuredVoltage = adcVoltage * VOLTAGE_FACTOR;

  // Example alarm: buzzer sounds when an object
  // is closer than the configured distance.
  // No valid echo means no distance alarm.
  bool nearObject =
    !isnan(distanceCm) &&
    distanceCm > 0 &&
    distanceCm < DISTANCE_ALARM_CM;

  setBuzzer(nearObject);

  // Relay is deliberately OFF by default.
  // Add your required relay-control condition here.
}

// ========== LCD ==========
void updateLCD() {
  lcd.clear();

  if (displayPage == 0) {
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");

    if (isnan(temperatureC)) {
      lcd.print("DHT error");
    } else {
      lcd.print(temperatureC, 1);
      lcd.print(" C");
    }

    lcd.setCursor(0, 1);
    lcd.print("Humidity: ");

    if (isnan(humidity)) {
      lcd.print("Error");
    } else {
      lcd.print(humidity, 1);
      lcd.print("%");
    }

    lcd.setCursor(0, 2);
    lcd.print("Distance: ");

    if (isnan(distanceCm)) {
      lcd.print("No echo");
    } else {
      lcd.print(distanceCm, 1);
      lcd.print(" cm");
    }

    lcd.setCursor(0, 3);
    lcd.print("MQ3 raw: ");
    lcd.print(mq3Raw);

  } else {
    lcd.setCursor(0, 0);
    lcd.print("Voltage: ");
    lcd.print(measuredVoltage, 2);
    lcd.print(" V");

    lcd.setCursor(0, 1);
    lcd.print("Relay: ");
    lcd.print(relayOn ? "ON" : "OFF");

    lcd.setCursor(0, 2);
    lcd.print("Buzzer: ");
    lcd.print(buzzerOn ? "ON" : "OFF");

    lcd.setCursor(0, 3);
    lcd.print("WiFi: ");
    lcd.print(WiFi.status() == WL_CONNECTED
              ? "Connected" : "Offline");
  }

  displayPage = 1 - displayPage;
}

// ========== THINGSPEAK UPLOAD ==========
void uploadToThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected; upload skipped.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  String url =
    "https://api.thingspeak.com/update?api_key=";
  url += WRITE_API_KEY;

  // Do not upload NaN values.
  if (!isnan(temperatureC)) {
    url += "&field1=" + String(temperatureC, 2);
  }

  if (!isnan(humidity)) {
    url += "&field2=" + String(humidity, 2);
  }

  if (!isnan(distanceCm)) {
    url += "&field3=" + String(distanceCm, 2);
  }

  url += "&field4=" + String(mq3Raw);
  url += "&field5=" + String(measuredVoltage, 3);
  url += "&field6=" + String(relayOn ? 1 : 0);
  url += "&field7=" + String(buzzerOn ? 1 : 0);

  if (!https.begin(client, url)) {
    Serial.println("HTTPS initialization failed.");
    return;
  }

  int httpCode = https.GET();

  if (httpCode > 0) {
    String response = https.getString();

    Serial.print("ThingSpeak HTTP: ");
    Serial.println(httpCode);

    Serial.print("Entry ID: ");
    Serial.println(response);
  } else {
    Serial.print("Upload failed: ");
    Serial.println(https.errorToString(httpCode));
  }

  https.end();
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);

  lcd.begin(20, 4);
  lcd.clear();
  lcd.print("ESP32 Sensor Monitor");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  analogReadResolution(12);

  // Establish safe OFF states before starting sensors.
  setRelay(false);
  setBuzzer(false);

  dht.begin();

  delay(1500);
  connectWiFi();

  delay(1500);
  lcd.clear();

  readSensors();
  updateLCD();

  // Allow the sensor values to settle before first upload.
  lastUpload = millis();
  lastDisplay = millis();
}

// ========== MAIN LOOP ==========
void loop() {
  unsigned long now = millis();

  // Read sensors every 2 seconds.
  static unsigned long lastRead = 0;

  if (now - lastRead >= 2000) {
    lastRead = now;

    readSensors();

    Serial.printf(
      "MQ3=%d, Distance=%.1f cm, Voltage=%.2f V\n",
      mq3Raw, distanceCm, measuredVoltage
    );

    updateLCD();
  }

  // Upload every 20 seconds.
  if (now - lastUpload >= 20000) {
    lastUpload = now;
    uploadToThingSpeak();
  }

  // Reconnect WiFi when needed.
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
  }
}
