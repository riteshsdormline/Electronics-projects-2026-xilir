
#include <SoftwareSerial.h>

// HC-05 / HC-06 Bluetooth module
// Arduino RX, TX
SoftwareSerial BT(2, 3);

// L293D motor control pins
#define M1_A 5
#define M1_B 6
#define M2_A 9
#define M2_B 10

void stopCar() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

void moveForward() {
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

void moveBackward() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

void turnLeft() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);
  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

void turnRight() {
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  pinMode(M1_A, OUTPUT);
  pinMode(M1_B, OUTPUT);
  pinMode(M2_A, OUTPUT);
  pinMode(M2_B, OUTPUT);

  stopCar();

  Serial.println("Bluetooth Car Ready");
  Serial.println("F=Forward B=Backward");
  Serial.println("L=Left R=Right S=Stop");
}

void loop() {
  if (BT.available()) {
    char cmd = BT.read();

    // Convert lowercase to uppercase
    if (cmd >= 'a' && cmd <= 'z') {
      cmd = cmd - 'a' + 'A';
    }

    switch (cmd) {
      case 'F':
        moveForward();
        BT.println("Forward");
        break;

      case 'B':
        moveBackward();
        BT.println("Backward");
        break;

      case 'L':
        turnLeft();
        BT.println("Left");
        break;

      case 'R':
        turnRight();
        BT.println("Right");
        break;

      case 'S':
        stopCar();
        BT.println("Stopped");
        break;
    }
  }
}
