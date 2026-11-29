#include <SoftwareSerial.h>
#include <LiquidCrystal.h>
#include <stdlib.h>
#include <dht.h>
#include <Servo.h>

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

#define dht_dpin A0

int mq135;
int mq7;
int mq5;
int i, j; // humidity, temperature
dht DHT;

// Servo
Servo myservo;

// Buffers for converting values to strings
char buf1[16];
char buf2[16];
char buf3[16];
char buf4[16];
char buf5[16];
char buf6[16];

String strmq135;
String strmq7;
String strmq5;
String stri;
String strj;

String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY"; // ← New ThingSpeak API Key

SoftwareSerial ser(5, 6); // RX, TX for ESP8266

void setup() {
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("IOT Sensor");
  delay(2000);
  lcd.clear();
  analogReference(DEFAULT);
  Serial.begin(9600);
  ser.begin(115200);

  // ESP8266 setup
  ser.println("AT+RST");
  delay(500);
  ser.println("AT+CWMODE=3");
  delay(500);
  ser.println("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"");
  delay(500);

  // Outputs (buzzers/relays)
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  pinMode(3, OUTPUT);
  digitalWrite(3, LOW);

  // Servo
  myservo.attach(4);  // Servo on pin 4
  myservo.write(0);   // Initial position

  // Inputs
  pinMode(A2, INPUT); // IR sensor
  pinMode(A3, INPUT); // MQ7
  pinMode(A4, INPUT); // MQ5
}

void loop() {
  // Read sensors
  DHT.read11(dht_dpin);
  i = DHT.humidity;
  j = DHT.temperature;
  mq135 = analogRead(A1); // MQ135
  mq7 = analogRead(A3);   // MQ7
  mq5 = analogRead(A4);   // MQ5

  // IR sensor controls servo
  if (digitalRead(A2) == 1) {
    myservo.write(90);  // Move servo when IR detects
  } else {
    myservo.write(0);   // Return to initial position
  }

  // 🔹 Alert logic
  if (digitalRead(A2) == 1 || i > 70 || j > 39 || mq135 > 400 || mq7 > 600 || mq5 > 500) {
    digitalWrite(2, HIGH);
    digitalWrite(3, HIGH);
    delay(500);
    digitalWrite(2, LOW);
    digitalWrite(3, LOW);
  }

  // 🔹 LCD Display
  lcd.setCursor(0, 0);
  lcd.print("m35:");
  lcd.print(mq135);
  lcd.setCursor(8, 0);
  lcd.print("mq7:");
  lcd.print(mq7);
  lcd.setCursor(0, 1);
  lcd.print("mq5:");
  lcd.print(mq5);
  lcd.setCursor(7, 1);
  lcd.print("H:");
  lcd.print(i);
  lcd.setCursor(12, 1);
  lcd.print("T:");
  lcd.print(j);

  // 🔹 Convert to string
  strmq135 = dtostrf(mq135, 4, 1, buf2);
  strmq7 = dtostrf(mq7, 4, 1, buf1);
  strmq5 = dtostrf(mq5, 4, 1, buf6);
  stri = dtostrf(i, 4, 1, buf3);
  strj = dtostrf(j, 4, 1, buf4);

  // Debug print to Serial Monitor
  Serial.print("MQ135: "); Serial.print(strmq135);
  Serial.print(" MQ7: "); Serial.print(strmq7);
  Serial.print(" MQ5: "); Serial.print(strmq5);
  Serial.print(" H: "); Serial.print(stri);
  Serial.print(" T: "); Serial.println(strj);

  // 🔹 Send data to ThingSpeak
  String cmd = "AT+CIPSTART=\"TCP\",\"184.106.153.149\",80";
  ser.println(cmd);
  if (ser.find("Error")) return;

  String getStr = "GET /update?api_key=";
  getStr += apiKey;
  getStr += "&field1="; getStr += strmq135; // MQ135
  getStr += "&field2="; getStr += stri;     // Humidity
  getStr += "&field3="; getStr += strj;     // Temperature
  getStr += "&field4="; getStr += strmq7;   // MQ7
  getStr += "&field5="; getStr += strmq5;   // MQ5
  getStr += "\r\n\r\n";

  cmd = "AT+CIPSEND=";
  cmd += String(getStr.length());
  ser.println(cmd);

  if (ser.find(">")) {
    ser.print(getStr);
  } else {
    ser.println("AT+CIPCLOSE");
  }

  delay(6000); // ThingSpeak requires delay
}
