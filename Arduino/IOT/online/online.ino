#include <LiquidCrystal.h>
#include <DHT.h>
#include <SoftwareSerial.h>

// =================================================
//          IoT SMART IRRIGATION SYSTEM
// =================================================

// =================================================
// LCD CONNECTION
// RS, EN, D4, D5, D6, D7
// =================================================

LiquidCrystal lcd(12, 11, 10, 9, 8, 7);

// =================================================
// SENSOR PINS
// =================================================

#define SOIL_PIN A2
#define RAIN_PIN A0
#define DHT_PIN  A1

#define DHTTYPE DHT11

DHT dht(DHT_PIN, DHTTYPE);

// =================================================
// RELAY
// =================================================

#define RELAY_PIN 13

// Active LOW relay
#define PUMP_ON  LOW
#define PUMP_OFF HIGH

// =================================================
// ESP8266
// Arduino RX = D6
// Arduino TX = D5
// =================================================

SoftwareSerial esp8266(6, 5);

// =================================================
// WIFI
// =================================================

String WIFI_SSID = "YOUR_WIFI_SSID";
String WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// =================================================
// THINGSPEAK
// =================================================

String API_KEY = "YOUR_THINGSPEAK_WRITE_API_KEY";

String SERVER = "184.106.153.149";

// =================================================
// SETUP
// =================================================

void setup()
{
  Serial.begin(9600);

  // ESP8266 serial
  esp8266.begin(115200);

  // LCD
  lcd.begin(16, 2);

  // DHT
  dht.begin();

  // Relay
  pinMode(RELAY_PIN, OUTPUT);

  // Pump OFF at startup
  digitalWrite(RELAY_PIN, PUMP_OFF);

  // -------------------------------------------------
  // STARTUP SCREEN
  // -------------------------------------------------

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("SMART IRRIGATION");

  lcd.setCursor(0, 1);
  lcd.print("System Starting");

  delay(2000);

  // -------------------------------------------------
  // WIFI
  // -------------------------------------------------

  connectWiFi();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("System Ready");

  delay(1500);
}

// =================================================
// MAIN LOOP
// =================================================

void loop()
{
  // =================================================
  // READ SOIL
  // =================================================

  int soilValue = analogRead(SOIL_PIN);

  // Convert to percentage
  int moisture = map(
    soilValue,
    1023,
    0,
    0,
    100
  );

  moisture = constrain(
    moisture,
    0,
    100
  );

  // =================================================
  // READ RAIN
  // =================================================

  int rainValue = analogRead(RAIN_PIN);

  bool raining = false;

  if (rainValue < 500)
  {
    raining = true;
  }

  // =================================================
  // READ DHT11
  // =================================================

  float humidity = dht.readHumidity();

  float temperature = dht.readTemperature();

  // =================================================
  // PUMP CONTROL
  // =================================================

  int pumpState = PUMP_OFF;

  // -------------------------------------------------
  // IF RAINING
  // -------------------------------------------------

  if (raining)
  {
    pumpState = PUMP_OFF;
  }

  // -------------------------------------------------
  // IF NO RAIN
  // -------------------------------------------------

  else
  {
    // Soil is dry
    if (moisture < 40)
    {
      pumpState = PUMP_ON;
    }

    // Soil is wet
    else
    {
      pumpState = PUMP_OFF;
    }
  }

  // Apply relay state
  digitalWrite(
    RELAY_PIN,
    pumpState
  );

  // =================================================
  // LCD DISPLAY
  // =================================================

  lcd.clear();

  // First line
  lcd.setCursor(0, 0);

  lcd.print("Moist:");
  lcd.print(moisture);
  lcd.print("%");

  if (raining)
  {
    lcd.print(" RAIN");
  }
  else
  {
    lcd.print(" DRY");
  }

  // Second line
  lcd.setCursor(0, 1);

  lcd.print("PUMP:");

  if (pumpState == PUMP_ON)
  {
    lcd.print(" ON ");
  }
  else
  {
    lcd.print(" OFF");
  }

  // =================================================
  // SERIAL MONITOR
  // =================================================

  Serial.println();
  Serial.println("========================");

  Serial.print("Soil Raw Value: ");
  Serial.println(soilValue);

  Serial.print("Soil Moisture: ");
  Serial.print(moisture);
  Serial.println("%");

  Serial.print("Rain Value: ");
  Serial.println(rainValue);

  Serial.print("Temperature: ");

  if (isnan(temperature))
  {
    Serial.println("DHT Error");
  }
  else
  {
    Serial.print(temperature);
    Serial.println(" C");
  }

  Serial.print("Humidity: ");

  if (isnan(humidity))
  {
    Serial.println("DHT Error");
  }
  else
  {
    Serial.print(humidity);
    Serial.println("%");
  }

  // Rain status
  if (raining)
  {
    Serial.println("Rain: DETECTED");
  }
  else
  {
    Serial.println("Rain: NOT DETECTED");
  }

  // Pump status
  if (pumpState == PUMP_ON)
  {
    Serial.println("Pump: ON");
  }
  else
  {
    Serial.println("Pump: OFF");
  }

  Serial.println("========================");

  // =================================================
  // SEND DATA TO THINGSPEAK
  // =================================================

  sendToThingSpeak(
    moisture,
    humidity,
    temperature,
    rainValue
  );

  // =================================================
  // WAIT
  // =================================================

  delay(15000);
}

// =================================================
// CONNECT ESP8266 TO WIFI
// =================================================

void connectWiFi()
{
  Serial.println("Connecting to WiFi...");

  // Test ESP8266
  esp8266.println("AT");

  delay(1000);

  // Station mode
  esp8266.println("AT+CWMODE=1");

  delay(1000);

  // Connect WiFi
  esp8266.println(
    "AT+CWJAP=\"" +
    WIFI_SSID +
    "\",\"" +
    WIFI_PASSWORD +
    "\""
  );

  delay(8000);

  Serial.println("WiFi connection completed.");
}

// =================================================
// SEND DATA TO THINGSPEAK
// =================================================

void sendToThingSpeak(
  int moisture,
  float humidity,
  float temperature,
  int rain
)
{
  // Don't send invalid DHT values
  if (isnan(humidity))
  {
    humidity = 0;
  }

  if (isnan(temperature))
  {
    temperature = 0;
  }

  // Create GET request
  String data =
    "GET /update?api_key=" +
    API_KEY +
    "&field1=" +
    String(moisture) +
    "&field2=" +
    String(humidity) +
    "&field3=" +
    String(temperature) +
    "&field4=" +
    String(rain) +
    " HTTP/1.1\r\n" +
    "Host: " +
    SERVER +
    "\r\n" +
    "Connection: close\r\n\r\n";

  // Start TCP
  esp8266.println(
    "AT+CIPSTART=\"TCP\",\"" +
    SERVER +
    "\",80"
  );

  delay(2000);

  // Send length
  esp8266.println(
    "AT+CIPSEND=" +
    String(data.length())
  );

  delay(1000);

  // Send request
  esp8266.print(data);

  delay(3000);

  // Close connection
  esp8266.println("AT+CIPCLOSE");

  Serial.println("ThingSpeak data sent.");
}
