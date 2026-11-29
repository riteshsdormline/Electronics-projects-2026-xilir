#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(9, 10);   // CE = D9, CSN = D10
const byte address[6] = "00001";

#define BUTTON_PIN 2

bool lastButtonState = HIGH;

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  if (!radio.begin()) {
    Serial.println("nRF24L01 NOT detected!");
    while (1);
  }

  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.stopListening();

  Serial.println("Transmitter Ready");
}

void loop() {

  bool buttonState = digitalRead(BUTTON_PIN);

  // Detect button press
  if (lastButtonState == HIGH && buttonState == LOW) {

    int command = 1;

    bool success = radio.write(&command, sizeof(command));

    if (success) {
      Serial.println("Button Pressed -> Command Sent");
    } else {
      Serial.println("Send Failed");
    }

    delay(300);   // debounce
  }

  lastButtonState = buttonState;
}
