#include <LiquidCrystal.h>
#include <DHT.h>
#include <SoftwareSerial.h>

// =============================================
// MINER'S IoT HELMET - ARDUINO + ESP8266
// =============================================

// LCD mapping: RS, EN, D4, D5, D6, D7 (Pins 7 to 12)
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP8266 SoftwareSerial (Arduino RX = 2, Arduino TX = 3)
SoftwareSerial esp8266(2, 3);

// DHT11 Configuration on A2
#define DHTPIN A2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Sensor & Actuator Pins
const int irPin = A0;      // IR Sensor
const int mq7Pin = A1;     // CO Sensor (MQ-7)
const int mq135Pin = A3;   // Air Quality Sensor (MQ-135)
const int buzzerPin = A4;  // Buzzer (used as digital output)

// Gas & Hazard Limits
const int MQ7_LIMIT = 400;
const int MQ135_LIMIT = 500;

// Wi-Fi & ThingSpeak Credentials
const char WIFI_SSID[] = "YOUR_WIFI_SSID";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
const char API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY"; // Your ThingSpeak Write API Key
const char HOST[] = "api.thingspeak.com";
const int PORT = 80;

// Variables
float temperature = NAN;
float humidity = NAN;
int mq7Val = 0;
int mq135Val = 0;
int irVal = 0;

bool wifiConnected = false;
unsigned long lastUpload = 0;
const unsigned long UPLOAD_INTERVAL = 20000; // 20 seconds (ThingSpeak limit)

// =============================================
// ESP8266 RESPONSE HELPER
// =============================================
bool waitFor(const char* target, unsigned long timeout) {
  String response = "";
  unsigned long start = millis();
  while (millis() - start < timeout) {
    while (esp8266.available()) {
      char c = esp8266.read();
      Serial.write(c); // Echo for debugging
      response += c;
      if (response.indexOf(target) >= 0) return true;
      if (response.indexOf("FAIL") >= 0 || response.indexOf("ERROR") >= 0) {
        if (strcmp(target, "FAIL") != 0) return false;
      }
      if (response.length() > 300) response.remove(0, 150);
    }
  }
  return false;
}

bool sendAT(const char* command, const char* expected, unsigned long timeout) {
  while (esp8266.available()) esp8266.read();
  esp8266.println(command);
  return waitFor(expected, timeout);
}

// =============================================
// ESP BAUD RATE & BOOT CHECK
// =============================================
bool espBegin() {
  esp8266.begin(9600);
  delay(100);
  if (sendAT("AT", "OK", 2000)) {
    Serial.println("\nESP8266 found at 9600");
    return true;
  }

  Serial.println("\nTrying ESP8266 at 115200...");
  esp8266.begin(115200);
  delay(100);
  esp8266.println("AT+UART_DEF=9600,8,1,0,0");
  delay(300);
  esp8266.println("AT+CIOBAUD=9600");
  delay(300);

  esp8266.begin(9600);
  delay(200);
  if (sendAT("AT", "OK", 2000)) {
    Serial.println("\nESP8266 switched to 9600");
    return true;
  }
  return false;
}

// =============================================
// WIFI CONNECTION
// =============================================
bool connectWiFi() {
  Serial.println("Initializing ESP8266...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");

  if (!espBegin()) {
    Serial.println("ESP8266 not responding - check wiring/power/CH_PD");
    lcd.setCursor(0, 1);
    lcd.print("ESP NO REPLY");
    delay(2000);
    return false;
  }

  sendAT("ATE0", "OK", 2000);
  sendAT("AT+CWMODE=1", "OK", 3000);
  sendAT("AT+CIPMUX=0", "OK", 3000);

  char command[150];
  snprintf(command, sizeof(command), "AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"", WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Connecting to Wi-Fi...");
  if (sendAT(command, "OK", 25000)) {
    Serial.println("\nWiFi connected successfully!");
    lcd.setCursor(0, 1);
    lcd.print("WiFi Connected  ");
    delay(1500);
    return true;
  }

  Serial.println("\nWiFi connection failed");
  lcd.setCursor(0, 1);
  lcd.print("WiFi Failed     ");
  delay(2000);
  return false;
}

// =============================================
// SETUP
// =============================================
void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);

  // Initialize pins
  pinMode(irPin, INPUT);
  pinMode(mq7Pin, INPUT);
  pinMode(mq135Pin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Miner Helmet Init");
  delay(2000);
  lcd.clear();

  wifiConnected = connectWiFi();
  lastUpload = millis() - UPLOAD_INTERVAL;
}

// =============================================
// MAIN LOOP
// =============================================
void loop() {
  // Read Sensors
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  mq7Val = analogRead(mq7Pin);
  mq135Val = analogRead(mq135Pin);
  irVal = digitalRead(irPin);

  // Hazard & Presence Alert Logic (Reversed IR Logic):
  // IR outputs LOW when obstacle/hazard is detected.
  bool hazardDetected = (mq7Val > MQ7_LIMIT) || (mq135Val > MQ135_LIMIT) || (irVal == LOW);

  if (hazardDetected) {
    digitalWrite(buzzerPin, HIGH);
  } else {
    digitalWrite(buzzerPin, LOW);
  }

  // Update LCD Single-Page View (Strictly fit within 16 chars)
  updateLCD();

  // ThingSpeak Upload Routine
  if (millis() - lastUpload >= UPLOAD_INTERVAL) {
    lastUpload = millis();
    if (wifiConnected) {
      if (!uploadThingSpeak()) {
        Serial.println("Upload failed, attempting reconnect...");
        wifiConnected = connectWiFi();
      }
    } else {
      wifiConnected = connectWiFi();
    }
  }

  delay(1000);
}

// =============================================
// LCD DISPLAY LAYOUT (Strict 16-Char Max Width)
// =============================================
void updateLCD() {
  char line1[17];
  char line2[17];

  int tDisplay = isnan(temperature) ? 0 : (int)temperature;
  int hDisplay = isnan(humidity) ? 0 : (int)humidity;

  // Reversed IR display: LOW = DET (Detected), HIGH = OK
  const char* irStatus = (irVal == LOW) ? "DET" : "OK ";

  // Row 1 format: "T:40C H:82 IR:DET" (Exactly 16 characters)
  snprintf(line1, sizeof(line1), "T:%2dC H:%2d IR:%s", tDisplay, hDisplay, irStatus);

  // Row 2 format: "A:334 C:212 BZ:1"
  int bzState = (digitalRead(buzzerPin) == HIGH) ? 1 : 0;
  snprintf(line2, sizeof(line2), "A:%3d C:%3d BZ:%d", mq135Val, mq7Val, bzState);

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// =============================================
// THINGSPEAK UPLOAD FUNCTION
// =============================================
bool uploadThingSpeak() {
  char request[350];
  int tVal = isnan(temperature) ? 0 : (int)temperature;
  int hVal = isnan(humidity) ? 0 : (int)humidity;

  snprintf(request, sizeof(request),
    "GET /update?api_key=%s&field1=%d&field2=%d&field3=%d&field4=%d&field5=%d HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n\r\n",
    API_KEY, tVal, hVal, mq7Val, mq135Val, irVal);

  Serial.println("Starting ThingSpeak upload...");

  if (!sendAT("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80", "OK", 10000)) {
    Serial.println("TCP connection failed");
    return false;
  }

  char sendCommand[30];
  snprintf(sendCommand, sizeof(sendCommand), "AT+CIPSEND=%u", (unsigned int)strlen(request));

  if (!sendAT(sendCommand, ">", 5000)) {
    Serial.println("CIPSEND failed");
    sendAT("AT+CIPCLOSE", "OK", 2000);
    return false;
  }

  esp8266.print(request);
  bool sent = waitFor("SEND OK", 10000);

  if (sent) Serial.println("Data successfully sent to ThingSpeak!");
  else Serial.println("Transmission failed");

  sendAT("AT+CIPCLOSE", "OK", 3000);
  return sent;
}
