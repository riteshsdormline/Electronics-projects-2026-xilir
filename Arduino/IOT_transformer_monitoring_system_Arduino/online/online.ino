#include <LiquidCrystal.h>
LiquidCrystal lcd(7,8,9,10,11,12);

#include <SoftwareSerial.h>
SoftwareSerial ser(5, 6); // RX, TX

#include <stdlib.h>
#include <dht.h>
#include <Wire.h>

#define dht_dpin A0
#define MPU_ADDR 0x68

// ThingSpeak API
String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY";

// Pins
const int trigPin = 2;
const int echoPin = 3;

dht DHT;

// Variables
int v, v1;
int i, j1;
int16_t ax, ay, az;

char buf1[16];
char buf2[16];
char buf3[16];
char buf4[16];
char buf5[16];

String stri, strj, strk, strk1, strj1;

void setup()
{
  Serial.begin(9600);
  ser.begin(115200);

  // MPU6050 Setup (A4 = SDA, A5 = SCL)
  Wire.begin();
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); // PWR_MGMT_1 register
  Wire.write(0);    // Wake up MPU6050
  Wire.endTransmission(true);

  // ESP8266 Setup
  ser.println("AT+RST");
  delay(2000);

  ser.println("AT+CWMODE=3");
  delay(2000);

  ser.println("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"");
  delay(5000);

  // Relay/Motor
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  analogReference(DEFAULT);

  // LCD
  lcd.begin(16,2);

  lcd.setCursor(0,0);
  lcd.print("IOT Transformer");

  lcd.setCursor(0,1);
  lcd.print("Health Monitor");

  delay(4000);
  lcd.clear();
}

void loop()
{
  long duration, inches, cm;

  // ---------------- SENSOR READINGS ----------------

  v = analogRead(A2);

  DHT.read11(dht_dpin);

  i  = DHT.humidity;
  j1 = DHT.temperature;

  // MPU6050 Accelerometer Readings
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); // ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);
  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();

  // Ultrasonic Sensor
  pinMode(trigPin, OUTPUT);

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  pinMode(echoPin, INPUT);

  duration = pulseIn(echoPin, HIGH);

  inches = microsecondsToInches(duration);
  cm     = microsecondsToCentimeters(duration);

  // Voltage
  v1 = map(analogRead(A3), 0, 1023, 0, 30);

  // ---------------- SERIAL MONITOR ----------------

  Serial.print("Distance: ");
  Serial.print(cm);
  Serial.println(" cm");

  Serial.print("Gas: ");
  Serial.println(v);

  Serial.print("Temperature: ");
  Serial.println(j1);

  Serial.print("Humidity: ");
  Serial.println(i);

  Serial.print("Voltage: ");
  Serial.println(v1);

  Serial.print("MPU6050 X: ");
  Serial.print(ax);
  Serial.print(" Y: ");
  Serial.print(ay);
  Serial.print(" Z: ");
  Serial.println(az);

  // ---------------- LCD DISPLAY ----------------

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("D:");
  lcd.print(cm);
  lcd.print("CM ");

  lcd.setCursor(9,0);
  lcd.print("V:");
  lcd.print(v1);
  lcd.print(" ");

  lcd.setCursor(0,1);
  lcd.print("G:");
  lcd.print(v);

  lcd.print(" T:");
  lcd.print(j1);

  lcd.print(" H:");
  lcd.print(i);

  delay(2000);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("MPU6050 Accel:");
  lcd.setCursor(0,1);
  lcd.print("X:");
  lcd.print(ax);
  lcd.print(" Y:");
  lcd.print(ay);
  lcd.print(" Z:");
  lcd.print(az);

  // ---------------- ALERT CONDITION ----------------

  if(j1 > 35 || i > 80 || v > 700)
  {
    digitalWrite(4, LOW);
  }
  else
  {
    digitalWrite(4, HIGH);
  }

  // ---------------- CONVERT VALUES ----------------

  strk  = dtostrf(cm, 3, 1, buf1);   // Distance
  strj  = dtostrf(v, 4, 1, buf2);    // Gas
  strj1 = dtostrf(j1, 4, 1, buf3);   // Temperature
  stri  = dtostrf(i, 3, 1, buf4);    // Humidity
  strk1 = dtostrf(v1, 3, 1, buf5);   // Voltage

  // ---------------- THINGSPEAK SEND ----------------

  String cmd = "AT+CIPSTART=\"TCP\",\"184.106.153.149\",80";

  ser.println(cmd);

  if(ser.find("Error"))
  {
    Serial.println("AT+CIPSTART error");
    return;
  }

  // SEND ALL VALUES TOGETHER
  String getStr = "GET /update?api_key=";
  getStr += apiKey;

  getStr += "&field1=";
  getStr += String(strk);

  getStr += "&field2=";
  getStr += String(strj);

  getStr += "&field3=";
  getStr += String(strj1);

  getStr += "&field4=";
  getStr += String(stri);

  getStr += "&field5=";
  getStr += String(strk1);

  getStr += "\r\n\r\n";

  // SEND LENGTH
  cmd = "AT+CIPSEND=";
  cmd += String(getStr.length());

  ser.println(cmd);

  if(ser.find(">"))
  {
    ser.print(getStr);
    Serial.println("Data Sent to ThingSpeak");
  }
  else
  {
    ser.println("AT+CIPCLOSE");
    Serial.println("AT+CIPCLOSE");
  }

  // ThingSpeak minimum delay
  delay(5000);
}

// ---------------- FUNCTIONS ----------------

long microsecondsToInches(long microseconds)
{
  return microseconds / 74 / 2;
}

long microsecondsToCentimeters(long microseconds)
{
  return microseconds / 29 / 2;
}
