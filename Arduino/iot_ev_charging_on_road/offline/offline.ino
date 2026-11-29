
// ============================================
// IoT EV ROAD CHARGING SYSTEM
// 8 IR Sensors + 8 Channel Relay
// Arduino UNO
// ============================================

const byte irPins[8] = {
  2, 3, 4, 5, 6, 7, 8, 9
};

const byte relayPins[8] = {
  A0, A1, A2, A3, A4, A5, 12, 13
};

// Change these if your modules are active HIGH
const byte IR_DETECTED = LOW;
const byte RELAY_ON = LOW;
const byte RELAY_OFF = HIGH;

void setup() {
  Serial.begin(9600);

  // Initialize relays OFF first
  for (byte i = 0; i < 8; i++) {
    digitalWrite(relayPins[i], RELAY_OFF);
    pinMode(relayPins[i], OUTPUT);
  }

  // Initialize IR sensors
  for (byte i = 0; i < 8; i++) {
    pinMode(irPins[i], INPUT);
  }

  Serial.println("EV Road Charging System Started");
}

void loop() {

  for (byte i = 0; i < 8; i++) {

    int sensorState = digitalRead(irPins[i]);

    if (sensorState == IR_DETECTED) {

      digitalWrite(relayPins[i], RELAY_ON);

      Serial.print("Charging Section ");
      Serial.print(i + 1);
      Serial.println(" : VEHICLE DETECTED - RELAY ON");

    } else {

      digitalWrite(relayPins[i], RELAY_OFF);

      Serial.print("Charging Section ");
      Serial.print(i + 1);
      Serial.println(" : NO VEHICLE - RELAY OFF");
    }
  }

  delay(200);
}
