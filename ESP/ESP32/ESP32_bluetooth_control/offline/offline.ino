
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// L293D motor driver pins
#define M1_A 16
#define M1_B 17
#define M2_A 18
#define M2_B 19

// Stop all motors
void stopCar() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

// Move forward
void moveForward() {
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);

  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

// Move backward
void moveBackward() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);

  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

// Turn left
void turnLeft() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);

  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

// Turn right
void turnRight() {
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);

  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

void setup() {
  Serial.begin(115200);

  // Start ESP32 built-in Bluetooth
  SerialBT.begin("ESP32_CAR");

  pinMode(M1_A, OUTPUT);
  pinMode(M1_B, OUTPUT);
  pinMode(M2_A, OUTPUT);
  pinMode(M2_B, OUTPUT);

  stopCar();

  Serial.println("ESP32 Bluetooth Car Ready");
  Serial.println("Bluetooth Name: ESP32_CAR");
  Serial.println("F = Forward");
  Serial.println("B = Backward");
  Serial.println("L = Left");
  Serial.println("R = Right");
  Serial.println("S = Stop");
}

void loop() {

  if (SerialBT.available()) {

    char cmd = SerialBT.read();

    // Convert lowercase to uppercase
    if (cmd >= 'a' && cmd <= 'z') {
      cmd = cmd - 'a' + 'A';
    }

    switch (cmd) {

      case 'F':
        moveForward();
        SerialBT.println("Forward");
        break;

      case 'B':
        moveBackward();
        SerialBT.println("Backward");
        break;

      case 'L':
        turnLeft();
        SerialBT.println("Left");
        break;

      case 'R':
        turnRight();
        SerialBT.println("Right");
        break;

      case 'S':
        stopCar();
        SerialBT.println("Stopped");
        break;

      default:
        break;
    }
  }
}
