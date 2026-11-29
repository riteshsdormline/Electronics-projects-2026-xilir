
/*
  IoT EV ROAD CHARGING SYSTEM
  Arduino UNO
  4 IR Sens+++++++++++++ors + 4 Channel Relay
*/

const byte irPins[4] = {2, 3, 4, 5};
const byte relayPins[4] = {A0, A1, A2, A3};

// LOW = object detected
const byte IR_DETECTED = LOW;

// Active LOW relay module
const byte RELAY_ON =LOW;
const byte RELAY_OFF = HIGH;

void setup() {
  Serial.begin(9600);

  // Initialize relays OFF
  for (byte i = 0; i < 4; i++) {
    digitalWrite(relayPins[i], RELAY_OFF);
    pinMode(relayPins[i], OUTPUT);
  }

  // Initialize IR sensors
  for (byte i = 0; i < 4; i++) {
    pinMode(irPins[i], INPUT);
  }

  Serial.println("EV Road Charging System Started");
}

void loop() {

  for (byte i = 0; i < 4; i++) {

    int sensorState = digitalRead(irPins[i]);

    if (sensorState == IR_DETECTED) {

      digitalWrite(relayPins[i], RELAY_ON);

      Serial.print("Section ");
      Serial.print(i + 1);
      Serial.println(" : VEHICLE DETECTED - RELAY ON");

    } else {

      digitalWrite(relayPins[i], RELAY_OFF);

      Serial.print("Section ");
      Serial.print(i + 1);
      Serial.println(" : NO VEHICLE - RELAY OFF");
    }
  }

  delay(200);
}
