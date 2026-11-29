#include <LiquidCrystal.h>

LiquidCrystal lcd(7,8,9,10,11,12);
#include <SoftwareSerial.h>

// include the library code:
int sensepin = A2;
int sensepin1 = A0;
#include <stdlib.h>
#include <dht.h>

#define dht_dpin A1

int mois1;
int rain;
int i, j;

dht DHT;

char buf1[16];
char buf2[16];
char buf3[16];
char buf4[16];

String strmois1;
String strrain;
String stri;
String strj;

String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY";

SoftwareSerial ser(5, 6); // RX, TX


void setup()
{
  // Initialize the IO and ISR
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  analogReference(DEFAULT);

  lcd.begin(16,2);

  lcd.setCursor(0,0);
  lcd.print("Smart Field");

  delay(2000);

  lcd.clear();

  Serial.begin(9600);
  ser.begin(115200);

  // reset ESP8266
  ser.println("AT+RST");
  delay(500);

  ser.println("AT+CWMODE=3");
  delay(500);

  ser.println("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"");
  delay(500);
}


void loop()
{
  // =====================================================
  // READ ALL SENSOR VALUES TOGETHER
  // =====================================================

  DHT.read11(dht_dpin);

  i = DHT.humidity;
  j = DHT.temperature;

  rain = map(analogRead(A0), 0, 1023, 100, 0);
  mois1 = map(analogRead(A2), 0, 1023, 100, 0);


  // =====================================================
  // LCD DISPLAY
  // =====================================================

  lcd.setCursor(0, 0);
  lcd.print("M1:");
  lcd.print(mois1);
  lcd.print(" ");

  lcd.setCursor(0, 1);
  lcd.print("R:");
  lcd.print(rain);
  lcd.print(" ");

  lcd.setCursor(8, 1);
  lcd.print("HT:");
  lcd.print(i);
  lcd.print(" ");

  lcd.setCursor(14, 1);
  lcd.print(j);


  // =====================================================
  // CONVERT VALUES TO STRING
  // =====================================================

  rain = analogRead(A0);
  mois1 = analogRead(A2);

  strmois1 = dtostrf(mois1, 4, 1, buf1);
  strrain = dtostrf(rain, 4, 1, buf2);

  stri = dtostrf(i, 4, 1, buf3);
  strj = dtostrf(j, 4, 1, buf4);


  // =====================================================
  // SERIAL PRINT
  // =====================================================

  Serial.print(strmois1);
  Serial.print(" ");

  Serial.print(strrain);
  Serial.print(" ");

  Serial.print(stri);
  Serial.print(" ");

  Serial.print(strj);
  Serial.print(" ");


  // =====================================================
  // SEND ALL 4 VALUES TO THINGSPEAK TOGETHER
  // =====================================================

  String cmd = "AT+CIPSTART=\"TCP\",\"";
  cmd += "184.106.153.149";
  cmd += "\",80";

  ser.println(cmd);

  if(ser.find("Error"))
  {
    Serial.println("AT+CIPSTART error");
    return;
  }


  // =====================================================
  // PREPARE SINGLE GET REQUEST
  // =====================================================

  String getStr = "GET /update?api_key=";
  getStr += apiKey;

  // Moisture
  getStr += "&field1=";
  getStr += String(mois1);

  // Humidity
  getStr += "&field2=";
  getStr += String(i);

  // Temperature
  getStr += "&field3=";
  getStr += String(j);

  // Rain
  getStr += "&field4=";
  getStr += String(rain);

  getStr += "\r\n\r\n";


  // =====================================================
  // SEND DATA
  // =====================================================

  cmd = "AT+CIPSEND=";
  cmd += String(getStr.length());

  ser.println(cmd);


  if(ser.find(">"))
  {
    ser.print(getStr);
  }
  else
  {
    ser.println("AT+CIPCLOSE");
    Serial.println("AT+CIPCLOSE");
  }


  // =====================================================
  // MOTOR CONTROL
  // =====================================================

  if(analogRead(sensepin1)<500)    // rain
  {
    digitalWrite(4, HIGH);
  }


  if(analogRead(sensepin1)>500)    // no rain
  {
    if(analogRead(sensepin)>500)    // no moisture
    {
      digitalWrite(4, LOW);
    }

    else if(analogRead(sensepin)<500)   // moisture
    {
      digitalWrite(4, HIGH);
    }
  }


  delay(6000);


  // =====================================================
  // MOTOR CONTROL - SECOND CHECK
  // =====================================================

  if(analogRead(sensepin1)<500)    // rain
  {
    digitalWrite(4, HIGH);
  }


  if(analogRead(sensepin1)>500)    // no rain
  {
    if(analogRead(sensepin)>500)    // no moisture
    {
      digitalWrite(4, LOW);
    }

    else if(analogRead(sensepin)<500)   // moisture
    {
      digitalWrite(4, HIGH);
    }
  }


  delay(6000);
}
