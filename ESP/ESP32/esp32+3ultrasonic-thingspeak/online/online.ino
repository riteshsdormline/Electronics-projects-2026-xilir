
#include <WiFi.h>
#include <HTTPClient.h>

// =====================================
// ESP32 - 3 ULTRASONIC SENSOR MONITOR
// ThingSpeak IoT Dashboard
// =====================================

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ThingSpeak API Key
String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY";

// ThingSpeak server
const char* server = "http://api.thingspeak.com/update";

// Ultrasonic Sensor 1
#define TRIG1 5
#define ECHO1 34

// Ultrasonic Sensor 2
#define TRIG2 18
#define ECHO2 35

// Ultrasonic Sensor 3
#define TRIG3 19
#define ECHO3 32

// Upload interval: 20 seconds
unsigned long previousMillis = 0;
const unsigned long interval = 20000;

// =====================================
// DISTANCE MEASUREMENT FUNCTION
// =====================================

float getDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(3);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  float distance = duration * 0.0343 / 2;

  return distance;
}

// =====================================
// WIFI CONNECTION
// =====================================

void connectWiFi() {

  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// =====================================
// SEND DATA TO THINGSPEAK
// =====================================

void sendToThingSpeak(float d1, float d2, float d3) {

  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;

    String url = String(server) +
                 "?api_key=" + apiKey +
                 "&field1=" + String(d1, 2) +
                 "&field2=" + String(d2, 2) +
                 "&field3=" + String(d3, 2);

    http.begin(url);

    int httpCode = http.GET();

    if (httpCode > 0) {

      String response = http.getString();

      Serial.print("ThingSpeak Response: ");
      Serial.println(response);

      if (response.toInt() > 0) {
        Serial.println("Data uploaded successfully!");
      } else {
        Serial.println("Upload rejected or update too soon.");
      }

    } else {

      Serial.println("ThingSpeak upload failed!");

    }

    http.end();

  } else {

    Serial.println("WiFi Disconnected!");

  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);

  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);

  pinMode(TRIG3, OUTPUT);
  pinMode(ECHO3, INPUT);

  connectWiFi();

  Serial.println("==============================");
  Serial.println("3 ULTRASONIC SENSOR MONITOR");
  Serial.println("ThingSpeak IoT System");
  Serial.println("==============================");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Read all three sensors
  float distance1 = getDistance(TRIG1, ECHO1);
  delay(60);

  float distance2 = getDistance(TRIG2, ECHO2);
  delay(60);

  float distance3 = getDistance(TRIG3, ECHO3);

  // Serial Monitor
  Serial.println();
  Serial.println("===== DISTANCE READINGS =====");

  Serial.print("Sensor 1: ");
  Serial.print(distance1);
  Serial.println(" cm");

  Serial.print("Sensor 2: ");
  Serial.print(distance2);
  Serial.println(" cm");

  Serial.print("Sensor 3: ");
  Serial.print(distance3);
  Serial.println(" cm");

  Serial.println("=============================");

  // Upload every 20 seconds
  if (millis() - previousMillis >= interval) {

    previousMillis = millis();

    sendToThingSpeak(
      distance1,
      distance2,
      distance3
    );
  }

  delay(500);
}
