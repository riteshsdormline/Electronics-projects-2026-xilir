
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <DHT.h>

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// ESP8266-01 serial: Arduino RX, TX
SoftwareSerial espSerial(2, 3);

// DHT11 data pin
#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Replace with your Wi-Fi credentials
const char WIFI_SSID[] = "YOUR_WIFI_SSID";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

String sendAT(String command, unsigned long timeout) {
  while (espSerial.available()) {
    espSerial.read();
  }

  espSerial.println(command);

  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (espSerial.available()) {
      response += (char)espSerial.read();
    }
  }

  Serial.println(command);
  Serial.println(response);

  return response;
}

void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);
  dht.begin();

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Arduino Uno");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);

  // Try ESP8266 communication
  String response = sendAT("AT", 2000);

  if (response.indexOf("OK") < 0) {
    lcd.clear();
    lcd.print("ESP8266 Error");
    lcd.setCursor(0, 1);
    lcd.print("Check power/baud");
    Serial.println("ESP8266 did not respond.");
    delay(2000);
  } else {
    sendAT("AT+CWMODE=1", 2000);

    lcd.clear();
    lcd.print("Connecting WiFi");

    String command = "AT+CWJAP=\"";
    command += WIFI_SSID;
    command += "\",\"";
    command += WIFI_PASSWORD;
    command += "\"";

    response = sendAT(command, 30000);

    if (response.indexOf("OK") >= 0 ||
        response.indexOf("WIFI GOT IP") >= 0) {
      lcd.clear();
      lcd.print("WiFi Connected");
      Serial.println("Wi-Fi connected.");
    } else {
      lcd.clear();
      lcd.print("WiFi Failed");
      Serial.println("Wi-Fi connection failed.");
    }

    delay(2000);
  }
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  lcd.clear();

  if (isnan(humidity) || isnan(temperature)) {
    lcd.setCursor(0, 0);
    lcd.print("DHT11 Error");
    lcd.setCursor(0, 1);
    lcd.print("Check D4/wiring");

    Serial.println("DHT11 reading failed.");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C");

    lcd.setCursor(0, 1);
    lcd.print("Humidity: ");
    lcd.print(humidity, 0);
    lcd.print("%");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity);
    Serial.println("%");
  }

  delay(2000);
}
