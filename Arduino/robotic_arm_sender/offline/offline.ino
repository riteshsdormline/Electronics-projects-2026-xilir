// TRANSMITTER - Robotic Hand

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(9, 10); // CE, CSN

const byte address[6] = "00001";

// Flex pins
int flexPin[5] = {A0, A1, A2, A3, A4};

// Button
#define BUTTON_PIN 2

// Data packet
int data[6];

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Start nRF24
  if (!radio.begin()) {
    Serial.println("ERROR: nRF24L01 not detected!");
    while (1);
  }

  radio.openWritingPipe(address);

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.setRetries(5, 15);

  radio.stopListening();

  Serial.println("TX Started...");
}

void loop() {

  // Read flex sensors
  for (int i = 0; i < 5; i++) {
    data[i] = analogRead(flexPin[i]);
  }

  // Button state
  // Pressed = 1
  // Released = 0
  data[5] = (digitalRead(BUTTON_PIN) == LOW) ? 1 : 0;

  // Send packet
  bool ok = radio.write(data, sizeof(data));

  // Serial monitor
  Serial.print("Send: ");

  for (int i = 0; i < 6; i++) {
    Serial.print(data[i]);
    Serial.print(" ");
  }

  Serial.print("| ");

  if (ok) {
    Serial.println("OK");
  } else {
    Serial.println("FAIL");
  }

  delay(50);
}
