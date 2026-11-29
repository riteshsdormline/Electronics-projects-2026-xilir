#include<LiquidCrystal.h>
LiquidCrystal lcd(7,8,9,10,11,12);
#include <SoftwareSerial.h>
long  t2=0, t3=0, t4=0;
SoftwareSerial ser(5, 6); // RX, TX
String stri, strj, strk;
char buf1[16];
char buf2[16];
char buf3[16];
// replace with your channel's thingspeak API key
String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY";

int count2=0;
int count3=0;
int i=0;
int sem=0;
int count =0;
int count1 =0;
int bill = 50;
long measurementStartTime = 0;
int sensepin = A4; //ir

void setup(){
  Serial.begin(9600);
  lcd.begin(16,2);

     ser.begin(115200);
// reset ESP8266
  ser.println("AT+RST");
   delay(500);
  ser.println("AT+CWMODE=3");
   delay(500);
  ser.println("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"");
  delay(500);

  lcd.setCursor(0,0);
      lcd.print("Meter");


      lcd.setCursor(0,1);
      lcd.print("Bill:");

      analogReference(DEFAULT);
      pinMode(A3, OUTPUT);
      digitalWrite(A3, HIGH); //relay
      pinMode(A5, OUTPUT);
      digitalWrite(A5, LOW); //buzzer
}

void loop(){
 // Serial.println(digitalRead(A0));
 if(digitalRead(A0)==0)
 {
   lcd.setCursor(0,0);
      lcd.print("Charging :Yes");
   digitalWrite(A3, LOW);
   i=1;
 }
  if(digitalRead(A0)==1)
 {
  i=0;
  count=0;
   lcd.setCursor(0,0);
      lcd.print("Charging :No ");
   digitalWrite(A3, HIGH);
 }
  if((i==1) && (sem == 0))
{
  sem = 1;
count1=count1+10;
  count=count+10;;
 // Serial.println(count);
}
lcd.setCursor(8,1);
      lcd.print(count);
 lcd.print("    ");

stri = dtostrf(count, 4, 1, buf1);

    Serial.println(stri);
//  Serial.println(" ");


     if(millis() - t2>15000 && sem==1)
  {
    sem=0;
    t2=millis();

   // TCP connection
  String cmd1 = "AT+CIPSTART=\"TCP\",\"";
  cmd1 += "184.106.153.149"; // api.thingspeak.com
  cmd1 += "\",80";
  ser.println(cmd1);

  if(ser.find("Error")){
    //Serial.println("AT+CIPSTART error");
    return;
  }


 // prepare GET string
  String getStr1 = "GET /update?api_key=";
  getStr1 += apiKey;
  getStr1 +="&field1=";
  getStr1 += String(stri);
  getStr1 += "\r\n\r\n";



// send data length
  cmd1 = "AT+CIPSEND=";
  cmd1 += String(getStr1.length());
  ser.println(cmd1);


   if(ser.find(">")){
    ser.print(getStr1);
  }
   else{
    ser.println("AT+CIPCLOSE");
    // alert user
    Serial.println("AT+CIPCLOSE");
  }
  }


}
