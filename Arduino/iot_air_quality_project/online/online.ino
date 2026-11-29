#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>

// =============================================
// IOT AIR QUALITY MONITORING SYSTEM
// ARDUINO UNO + ESP8266 ESP-01 + THINGSPEAK
// =============================================

// LCD: RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP8266: SoftwareSerial(Arduino RX, Arduino TX)
// Matches your wiring: ESP TX -> D3, ESP RX -> D2
SoftwareSerial esp8266(3, 2);

// DHT11
#define DHTPIN A3
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// =============================================
// PIN CONFIGURATION
// =============================================

#define MQ5_PIN A0
#define MQ7_PIN A1
#define MQ135_PIN A2

#define LED_PIN 4
#define BUZZER_PIN 5

// =============================================
// WIFI CONFIGURATION
// =============================================

const char WIFI_SSID[] = "YOUR_WIFI_SSID";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Use your NEW ThingSpeak Write API Key
const char API_KEY[] = "YOUR_THINGSPEAK_WRITE_API_KEY";

// =============================================
// GAS ALERT THRESHOLDS (RAW ADC)
// =============================================

int MQ5_LIMIT = 450;
int MQ7_LIMIT = 500;
int MQ135_LIMIT = 400;

// =============================================
// SENSOR VARIABLES
// =============================================

int mq5Value = 0;
int mq7Value = 0;
int mq135Value = 0;

float temperature = NAN;
float humidity = NAN;

bool wifiConnected = false;

// =============================================
// TIMERS
// =============================================

unsigned long lastSensorRead = 0;
unsigned long lastDHTRead = 0;
unsigned long lastLCDUpdate = 0;
unsigned long lastUpload = 0;
unsigned long lastWiFiAttempt = 0;

const unsigned long SENSOR_INTERVAL = 500;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long LCD_INTERVAL = 500;
const unsigned long UPLOAD_INTERVAL = 20000;
const unsigned long WIFI_RETRY_INTERVAL = 30000;

// =============================================
// ESP8266 RESPONSE FUNCTION
// =============================================

bool waitFor(const char* target, unsigned long timeout) {
  String response = "";
  unsigned long start = millis();
  while (millis() - start < timeout) {
    while (esp8266.available()) {
      char c = esp8266.read();
      Serial.write(c);              // echo ESP reply for debugging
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

// =============================================
// SEND AT COMMAND
// =============================================

bool sendAT(const char* command, const char* expected, unsigned long timeout) {
  while (esp8266.available()) esp8266.read();
  esp8266.println(command);
  return waitFor(expected, timeout);
}

// =============================================
// ESP BAUD DETECT
// Most ESP-01 modules ship at 115200, which SoftwareSerial
// can't receive reliably. If found at 115200, switch it to 9600.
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
  esp8266.println("AT+CIOBAUD=9600");   // older firmware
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
  Serial.println("Checking ESP8266...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi connecting");

  if (!espBegin()) {
    Serial.println("ESP8266 not responding - check wiring/power");
    lcd.setCursor(0, 1);
    lcd.print("ESP NO REPLY");
    delay(1500);
    return false;
  }

  sendAT("ATE0", "OK", 2000);
  sendAT("AT+CWMODE=1", "OK", 3000);
  sendAT("AT+CIPMUX=0", "OK", 3000);

  char command[150];
  snprintf(command, sizeof(command), "AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"", WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Connecting to WiFi...");

  if (sendAT(command, "OK", 25000)) {
    Serial.println("\nWiFi connected!");
    lcd.setCursor(0, 1);
    lcd.print("WiFi OK         ");
    delay(1000);
    return true;
  }

  Serial.println("\nWiFi connection failed");
  lcd.setCursor(0, 1);
  lcd.print("WiFi FAIL       ");
  delay(1500);
  return false;
}

// =============================================
// READ SENSORS
// =============================================

void readSensors() {
  unsigned long now = millis();
  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = now;
    mq5Value = analogRead(MQ5_PIN);
    mq7Value = analogRead(MQ7_PIN);
    mq135Value = analogRead(MQ135_PIN);
  }
  if (now - lastDHTRead >= DHT_INTERVAL) {
    lastDHTRead = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temperature = t;
      humidity = h;
    }
  }
}

// =============================================
// AIR QUALITY ALERT
// =============================================

bool checkAirQuality() {
  bool alert = mq5Value > MQ5_LIMIT || mq7Value > MQ7_LIMIT || mq135Value > MQ135_LIMIT;
  digitalWrite(LED_PIN, alert ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, alert ? HIGH : LOW);
  return alert;
}

// =============================================
// LCD DISPLAY
// Line 1: 5:245 7:180 M320
// Line 2: T:28C H:60% A:OK
// =============================================

void displayLCD() {
  char line1[17];
  char line2[17];

  int mq5Display = map(mq5Value, 0, 1023, 0, 999);
  int mq7Display = map(mq7Value, 0, 1023, 0, 999);
  int mq135Display = map(mq135Value, 0, 1023, 0, 999);

  bool alert = checkAirQuality();

  snprintf(line1, sizeof(line1), "5:%03d 7:%03d M%03d", mq5Display, mq7Display, mq135Display);

  if (!isnan(temperature) && !isnan(humidity)) {
    snprintf(line2, sizeof(line2), "T:%dC H:%d%% A:%s", (int)temperature, (int)humidity, alert ? "BAD" : "OK ");
  } else {
    snprintf(line2, sizeof(line2), "T:-- H:-- A:%s  ", alert ? "BAD" : "OK ");
  }

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// =============================================
// THINGSPEAK UPLOAD
// =============================================

bool uploadThingSpeak() {
  char request[300];
  int tempValue = isnan(temperature) ? -1 : (int)temperature;
  int humidityValue = isnan(humidity) ? -1 : (int)humidity;

  snprintf(request, sizeof(request),
    "GET /update?api_key=%s&field1=%d&field2=%d&field3=%d&field4=%d&field5=%d HTTP/1.1\r\n"
    "Host: api.thingspeak.com\r\n"
    "Connection: close\r\n\r\n",
    API_KEY, mq5Value, mq7Value, mq135Value, tempValue, humidityValue);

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

  if (sent) Serial.println("Request sent to ThingSpeak");
  else Serial.println("Request transmission failed");

  sendAT("AT+CIPCLOSE", "OK", 3000);
  return sent;
}

// =============================================
// SERIAL MONITOR
// =============================================

void printReadings() {
  Serial.println("--------------------------");
  Serial.print("MQ5: ");   Serial.println(mq5Value);
  Serial.print("MQ7: ");   Serial.println(mq7Value);
  Serial.print("MQ135: "); Serial.println(mq135Value);
  Serial.print("Temperature: "); Serial.println(temperature);
  Serial.print("Humidity: ");    Serial.println(humidity);
  Serial.print("WiFi: ");  Serial.println(wifiConnected ? "CONNECTED" : "NOT CONNECTED");
  Serial.println("--------------------------");
}

// =============================================
// SETUP
// =============================================

void setup() {
  Serial.begin(9600);

  lcd.begin(16, 2);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("AIR QUALITY");
  lcd.setCursor(0, 1);
  lcd.print("MONITOR START");

  Serial.println("Air Quality System Started");
  delay(2000);

  lastWiFiAttempt = millis();
  wifiConnected = connectWiFi();
  lcd.clear();

  lastUpload = millis() - UPLOAD_INTERVAL;
}

// =============================================
// MAIN LOOP
// =============================================

void loop() {
  unsigned long now = millis();

  readSensors();

  if (now - lastLCDUpdate >= LCD_INTERVAL) {
    lastLCDUpdate = now;
    displayLCD();
  }

  static unsigned long lastSerial = 0;
  if (now - lastSerial >= 2000) {
    lastSerial = now;
    printReadings();
  }

  if (!wifiConnected && now - lastWiFiAttempt >= WIFI_RETRY_INTERVAL) {
    lastWiFiAttempt = now;
    wifiConnected = connectWiFi();
    lcd.clear();
  }

  if (now - lastUpload >= UPLOAD_INTERVAL) {
    lastUpload = now;
    if (wifiConnected) {
      if (!uploadThingSpeak()) {
        wifiConnected = false;
        lastWiFiAttempt = millis();
      }
    } else {
      Serial.println("WiFi unavailable - upload skipped");
    }
  }
}
