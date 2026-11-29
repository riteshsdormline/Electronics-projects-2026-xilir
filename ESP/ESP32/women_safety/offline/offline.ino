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

  Serial.println("System Ready!");
}

void loop()
{
  // BUTTON PRESSED ONCE → Buzzer ON automatically (stays ON)
  if (digitalRead(SOS_BUTTON) == LOW && pressed == false)
  {
    pressed = true;
    delay(200);  // simple debounce

    Serial.println("SOS BUTTON PRESSED! Buzzer ON");

    tone(BUZZER, 2000);               // 🔊 Buzzer ON (stays ON)

    Serial.println("Offline alert: no phone notification sent.");
  }

  // Button released — do NOTHING, buzzer stays ON
  if (digitalRead(SOS_BUTTON) == HIGH && pressed == true)
  {
    pressed = false;
    // noTone() removed — buzzer keeps ringing 🔊
  }
}
