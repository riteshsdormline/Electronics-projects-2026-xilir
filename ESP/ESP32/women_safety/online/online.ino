#define BLYNK_TEMPLATE_ID "TMPL34R7ESs7G"
#define BLYNK_TEMPLATE_NAME "1Women Safety"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// Pins (ESP32-C3 Super Mini)
#define SOS_BUTTON 5
#define BUZZER 3

bool pressed = false;

void setup()
{
  Serial.begin(115200);

  pinMode(SOS_BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  noTone(BUZZER);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Blynk.virtualWrite(V0, 0);   // Phone LED OFF at start

  Serial.println("System Ready!");
}

void loop()
{
  Blynk.run();

  // BUTTON PRESSED ONCE → Buzzer ON automatically (stays ON)
  if (digitalRead(SOS_BUTTON) == LOW && pressed == false)
  {
    pressed = true;
    delay(200);  // simple debounce

    Serial.println("SOS BUTTON PRESSED! Buzzer ON");

    tone(BUZZER, 2000);               // 🔊 Buzzer ON (stays ON)

    Blynk.virtualWrite(V0, 255);      // 📱 Phone LED ON

    Blynk.logEvent("sos_alert", "SOS! Emergency button has been pressed.");
  }

  // Button released — do NOTHING, buzzer stays ON
  if (digitalRead(SOS_BUTTON) == HIGH && pressed == true)
  {
    pressed = false;
    // noTone() removed — buzzer keeps ringing 🔊
  }
}
