const byte PIR_PIN = 4;
const byte RELAY_PIN = 7;
const byte SOUND_PIN = 8;
const byte BUTTON_PIN = 13;

bool relayState = false;

bool lastPirState = LOW;
bool lastButtonState = HIGH;
bool lastSoundState = HIGH;

unsigned long lastPirToggle = 0;
unsigned long lastSoundToggle = 0;
unsigned long lastButtonToggle = 0;

const unsigned long debounceTime = 500;

// Change these if your relay works opposite
const byte RELAY_ON = HIGH;
const byte RELAY_OFF = LOW;

void setup() {
  Serial.begin(9600);

  pinMode(PIR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(SOUND_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(RELAY_PIN, RELAY_OFF);

  Serial.println("System Ready");
}

void loop() {

  // =====================================================
  // PIR: NEW MOTION = TOGGLE RELAY ONCE
  // =====================================================

  bool pirState = digitalRead(PIR_PIN);

  // Detect LOW -> HIGH transition
  if (pirState == HIGH && lastPirState == LOW) {

    if (millis() - lastPirToggle > debounceTime) {
      toggleRelay();

      lastPirToggle = millis();

      Serial.println("PIR: Hand/Motion detected");
    }
  }

  lastPirState = pirState;


  // =====================================================
  // BUTTON: PRESS = TOGGLE RELAY
  // =====================================================

  bool buttonState = digitalRead(BUTTON_PIN);

  // Button pressed = LOW
  if (buttonState == LOW && lastButtonState == HIGH) {

    if (millis() - lastButtonToggle > debounceTime) {
      toggleRelay();

      lastButtonToggle = millis();

      Serial.println("Button pressed");
    }
  }

  lastButtonState = buttonState;


  // =====================================================
  // SOUND SENSOR: DETECTION = TOGGLE RELAY
  // =====================================================

  bool soundState = digitalRead(SOUND_PIN);

  // Detect HIGH -> LOW transition
  if (soundState == LOW && lastSoundState == HIGH) {

    if (millis() - lastSoundToggle > debounceTime) {
      toggleRelay();

      lastSoundToggle = millis();

      Serial.println("Sound detected");
    }
  }

  lastSoundState = soundState;
}


// =====================================================
// RELAY TOGGLE FUNCTION
// =====================================================

void toggleRelay() {

  relayState = !relayState;

  if (relayState) {
    digitalWrite(RELAY_PIN, RELAY_ON);
    Serial.println("RELAY ON");
  }
  else {
    digitalWrite(RELAY_PIN, RELAY_OFF);
    Serial.println("RELAY OFF");
  }
}
