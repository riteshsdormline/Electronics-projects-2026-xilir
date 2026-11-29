// ======================================================
// ESP32 BIKE SAFETY SYSTEM FINAL
// MPU6050 + GPS + GSM + LCD + BUZZER + MANUAL SOS
// ======================================================

#include <Wire.h>
#include <LiquidCrystal.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ======================================================
// LCD
// ======================================================

LiquidCrystal lcd(19, 23, 18, 17, 16, 15);

// ======================================================
// MPU6050
// ======================================================

Adafruit_MPU6050 mpu;

// Accident Threshold
float accidentThreshold = 70.0;

// ======================================================
// PINS
// ======================================================

#define BUZZER_PIN 25
#define BTN_PIN    14

// ======================================================
// GPS
// ======================================================

HardwareSerial GPSSerial(1);
TinyGPSPlus gps;

// GPS TX -> ESP32 RX
// GPS RX -> ESP32 TX

const int GPS_RX_PIN = 5;
const int GPS_TX_PIN = 4;

const uint32_t GPSBaud = 9600;

// ======================================================
// GSM
// ======================================================

HardwareSerial GSMSerial(2);

const int GSM_RX_PIN = 26;
const int GSM_TX_PIN = 27;

String phoneNumber = "YOUR_PHONE_NUMBER";

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  // ======================================================
  // LCD
  // ======================================================

  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("Bike Safety");

  lcd.setCursor(0, 1);
  lcd.print("Initializing");

  delay(2000);

  lcd.clear();

  // ======================================================
  // MPU6050
  // ======================================================

  Wire.begin(21, 22);

  if (!mpu.begin()) {

    Serial.println("MPU6050 NOT FOUND");

    lcd.setCursor(0, 0);
    lcd.print("MPU FAIL");

    while (1);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("MPU6050 Ready");

  lcd.setCursor(0, 0);
  lcd.print("MPU6050 OK");

  delay(2000);

  lcd.clear();

  // ======================================================
  // GPS
  // ======================================================

  GPSSerial.begin(GPSBaud, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  // ======================================================
  // GSM
  // ======================================================

  GSMSerial.begin(9600, SERIAL_8N1, GSM_RX_PIN, GSM_TX_PIN);

  // ======================================================
  // PINS
  // ======================================================

  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(BTN_PIN, INPUT_PULLUP);

  digitalWrite(BUZZER_PIN, LOW);

  // ======================================================
  // GSM INIT
  // ======================================================

  GSMSerial.println("AT");

  delay(1000);

  GSMSerial.println("AT+CMGF=1");

  delay(1000);

  Serial.println("System Ready");
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  // ======================================================
  // GPS READ
  // ======================================================

  while (GPSSerial.available() > 0) {

    gps.encode(GPSSerial.read());
  }

  // ======================================================
  // MPU6050 READ
  // ======================================================

  sensors_event_t a, g, temp;

  mpu.getEvent(&a, &g, &temp);

  float ax = a.acceleration.x;
  float ay = a.acceleration.y;
  float az = a.acceleration.z;

  // ======================================================
  // IMPACT VALUE
  // ======================================================

  float impact = abs(ax) + abs(ay) + abs(az);

  // ======================================================
  // SERIAL PRINT
  // ======================================================

  Serial.print("AX: ");
  Serial.print(ax);

  Serial.print(" AY: ");
  Serial.print(ay);

  Serial.print(" AZ: ");
  Serial.println(az);

  Serial.print("Impact: ");
  Serial.println(impact);

  // ======================================================
  // GPS DISPLAY
  // ======================================================

  lcd.clear();

  if (gps.location.isValid()) {

    lcd.setCursor(0, 0);
    lcd.print("GPS FIX");

    lcd.setCursor(0, 1);

    lcd.print(gps.location.lat(), 2);

    lcd.print(",");

    lcd.print(gps.location.lng(), 2);

    Serial.print("Latitude: ");
    Serial.println(gps.location.lat(), 6);

    Serial.print("Longitude: ");
    Serial.println(gps.location.lng(), 6);
  }
  else {

    lcd.setCursor(0, 0);
    lcd.print("GPS INVALID");

    lcd.setCursor(0, 1);
    lcd.print("Waiting Fix");

    Serial.println("GPS INVALID");
  }

  // ======================================================
  // MANUAL SOS BUTTON
  // ======================================================

  bool manualSOS = false;

  if (digitalRead(BTN_PIN) == LOW) {

    delay(300);

    if (digitalRead(BTN_PIN) == LOW) {

      manualSOS = true;

      Serial.println("Manual SOS Triggered");
    }
  }

  // ======================================================
  // ACCIDENT OR MANUAL SOS
  // ======================================================

  if (impact > accidentThreshold || manualSOS) {

    Serial.println("Possible Accident / SOS!");

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("!! ALERT !!");

    lcd.setCursor(0, 1);
    lcd.print("Cancel in 10s");

    digitalWrite(BUZZER_PIN, HIGH);

    bool cancelled = false;

    unsigned long startTime = millis();

    // ======================================================
    // 10 SECOND CANCEL WINDOW
    // ======================================================

    while (millis() - startTime < 10000) {

      while (GPSSerial.available() > 0) {

        gps.encode(GPSSerial.read());
      }

      // Press button again to cancel
      if (digitalRead(BTN_PIN) == LOW) {

        delay(300);

        if (digitalRead(BTN_PIN) == LOW) {

          cancelled = true;

          break;
        }
      }

      int remaining = 10 - ((millis() - startTime) / 1000);

      lcd.setCursor(0, 1);

      lcd.print("Sending in ");

      lcd.print(remaining);

      lcd.print(" ");

      delay(100);
    }

    // ======================================================
    // ALERT CANCELLED
    // ======================================================

    if (cancelled) {

      Serial.println("Alert Cancelled");

      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print("Alert Cancel");

      lcd.setCursor(0, 1);
      lcd.print("System Safe");

      digitalWrite(BUZZER_PIN, LOW);

      delay(3000);
    }

    // ======================================================
    // SEND SMS
    // ======================================================

    else {

      Serial.println("Sending Emergency SMS");

      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print("Sending SMS");

      lcd.setCursor(0, 1);

      if (manualSOS) {

        lcd.print("Manual SOS");
      }
      else {

        lcd.print("Accident Alert");
      }

      sendAccidentSMS();

      digitalWrite(BUZZER_PIN, LOW);

      delay(10000);
    }
  }

  delay(1000);
}

// ======================================================
// SEND SMS FUNCTION
// ======================================================

void sendAccidentSMS() {

  String sms;

  // ======================================================
  // CREATE MESSAGE
  // ======================================================

  if (gps.location.isValid()) {

    sms = "EMERGENCY ALERT!\n";

    sms += "Location:\n";

    sms += "http://maps.google.com/maps?q=loc:";

    sms += String(gps.location.lat(), 6);

    sms += ",";

    sms += String(gps.location.lng(), 6);
  }
  else {

    sms = "EMERGENCY ALERT!\nGPS LOCATION NOT AVAILABLE";
  }

  Serial.println("Preparing SMS...");

  Serial.println(sms);

  // ======================================================
  // CHECK GSM
  // ======================================================

  GSMSerial.println("AT");

  bool gsmReady = false;

  String response = "";

  unsigned long gsmTime = millis();

  while (millis() - gsmTime < 3000) {

    while (GSMSerial.available()) {

      char c = GSMSerial.read();

      response += c;

      Serial.write(c);

      if (response.indexOf("OK") != -1) {

        gsmReady = true;
      }
    }
  }

  // ======================================================
  // GSM NOT CONNECTED
  // ======================================================

  if (!gsmReady) {

    Serial.println("GSM NOT CONNECTED");

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("GSM ERROR");

    lcd.setCursor(0, 1);
    lcd.print("No Module");

    return;
  }

  // ======================================================
  // TEXT MODE
  // ======================================================

  GSMSerial.println("AT+CMGF=1");

  delay(1000);

  // ======================================================
  // SEND PHONE NUMBER
  // ======================================================

  GSMSerial.print("AT+CMGS=\"");

  GSMSerial.print(phoneNumber);

  GSMSerial.println("\"");

  // Wait for >

  bool gotPrompt = false;

  unsigned long promptTime = millis();

  while (millis() - promptTime < 5000) {

    while (GSMSerial.available()) {

      char c = GSMSerial.read();

      Serial.write(c);

      if (c == '>') {

        gotPrompt = true;
      }
    }

    if (gotPrompt) {

      break;
    }
  }

  // ======================================================
  // NO GSM PROMPT
  // ======================================================

  if (!gotPrompt) {

    Serial.println("NO GSM PROMPT");

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("SMS FAILED");

    lcd.setCursor(0, 1);
    lcd.print("No Prompt");

    return;
  }

  // ======================================================
  // SEND SMS
  // ======================================================

  GSMSerial.print(sms);

  delay(500);

  GSMSerial.write(26);

  Serial.println("Waiting GSM Reply...");

  bool smsSuccess = false;

  String finalResponse = "";

  unsigned long smsTime = millis();

  while (millis() - smsTime < 10000) {

    while (GSMSerial.available()) {

      char c = GSMSerial.read();

      finalResponse += c;

      Serial.write(c);

      if (finalResponse.indexOf("OK") != -1) {

        smsSuccess = true;
      }

      if (finalResponse.indexOf("ERROR") != -1) {

        smsSuccess = false;

        break;
      }
    }

    if (smsSuccess) {

      break;
    }
  }

  // ======================================================
  // FINAL RESULT
  // ======================================================

  lcd.clear();

  if (smsSuccess) {

    Serial.println("SMS SENT SUCCESSFULLY");

    lcd.setCursor(0, 0);
    lcd.print("SMS SENT");

    lcd.setCursor(0, 1);
    lcd.print("Emergency Msg");
  }
  else {

    Serial.println("SMS FAILED");

    lcd.setCursor(0, 0);
    lcd.print("SMS FAILED");

    lcd.setCursor(0, 1);
    lcd.print("Check GSM");
  }

  delay(3000);
}
