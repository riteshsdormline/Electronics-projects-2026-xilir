
#include <SoftwareSerial.h>

// Arduino RX, TX
SoftwareSerial BT(2, 3);

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  Serial.println("HC-05 TEST STARTED");
  Serial.println("Pair phone with HC-05.");
  Serial.println("Send a message from your Bluetooth Terminal.");
}

void loop() {
  // Data received from phone
  while (BT.available()) {
    char c = BT.read();
    Serial.write(c);
  }

  // Data sent from Serial Monitor to phone
  while (Serial.available()) {
    char c = Serial.read();
    BT.write(c);
  }
}
