// Reconstructed from the diagnostic setup recorded in the project history.
// Arduino Uno SoftwareSerial: ESP TX -> D2, ESP RX <- D3 (level shifting required).
#include <SoftwareSerial.h>
SoftwareSerial esp(2, 3); // Arduino RX, TX
void setup() {
  Serial.begin(9600);
  esp.begin(9600);
  Serial.println("ESP-01 AT Command Test");
}
void loop() {
  while (esp.available()) Serial.write(esp.read());
  while (Serial.available()) esp.write(Serial.read());
}
