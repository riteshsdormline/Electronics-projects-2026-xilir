#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// -------------------------
// Motor Driver 1
// Existing 2 Motors
// -------------------------
#define ENA 13
#define IN1 27
#define IN2 26

#define IN3 25
#define IN4 33
#define ENB 32


// -------------------------
// Motor 3
// -------------------------
#define MOTOR3_IN1 16
#define MOTOR3_IN2 17


// -------------------------
// Motor 4
// -------------------------
#define MOTOR4_IN1 18
#define MOTOR4_IN2 19


// -------------------------
// DC FAN
// -------------------------
#define FAN_PIN 21


void setup() {

  // Existing motors
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);


  // Motor 3
  pinMode(MOTOR3_IN1, OUTPUT);
  pinMode(MOTOR3_IN2, OUTPUT);


  // Motor 4
  pinMode(MOTOR4_IN1, OUTPUT);
  pinMode(MOTOR4_IN2, OUTPUT);


  // DC Fan
  pinMode(FAN_PIN, OUTPUT);


  // =====================================================
  // STARTING STATE - EVERYTHING OFF
  // =====================================================

  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  digitalWrite(MOTOR3_IN1, LOW);
  digitalWrite(MOTOR3_IN2, LOW);

  digitalWrite(MOTOR4_IN1, LOW);
  digitalWrite(MOTOR4_IN2, LOW);

  digitalWrite(FAN_PIN, LOW);


  // Bluetooth
  SerialBT.begin("SEED SPRAER");

  Serial.begin(115200);

  Serial.println("SEED SPRAER Bluetooth Car Ready");
  Serial.println("Everything OFF at startup");
  Serial.println("F = Forward");
  Serial.println("B = Backward");
  Serial.println("L = Left");
  Serial.println("R = Right");
  Serial.println("S = Stop");
  Serial.println("D = Fan ON");
  Serial.println("E = Fan OFF");
}


void loop() {

  if (SerialBT.available()) {

    char command = SerialBT.read();

    // Convert lowercase to uppercase
    command = toupper(command);


    if (command == 'F') {
      forward();
    }

    else if (command == 'B') {
      backward();
    }

    else if (command == 'L') {
      left();
    }

    else if (command == 'R') {
      right();
    }

    else if (command == 'S') {
      stopCar();
    }

    // -------------------------
    // DC FAN
    // -------------------------
    else if (command == 'D') {
      digitalWrite(FAN_PIN, HIGH);
    }

    else if (command == 'E') {
      digitalWrite(FAN_PIN, LOW);
    }
  }
}


// =====================================================
// FORWARD
// =====================================================

void forward() {

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  // Motor 3
  digitalWrite(MOTOR3_IN1, HIGH);
  digitalWrite(MOTOR3_IN2, LOW);

  // Motor 4
  digitalWrite(MOTOR4_IN1, HIGH);
  digitalWrite(MOTOR4_IN2, LOW);
}


// =====================================================
// BACKWARD
// =====================================================

void backward() {

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  // Motor 3
  digitalWrite(MOTOR3_IN1, LOW);
  digitalWrite(MOTOR3_IN2, HIGH);

  // Motor 4
  digitalWrite(MOTOR4_IN1, LOW);
  digitalWrite(MOTOR4_IN2, HIGH);
}


// =====================================================
// LEFT
// =====================================================

void left() {

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  // Motor 3
  digitalWrite(MOTOR3_IN1, LOW);
  digitalWrite(MOTOR3_IN2, HIGH);

  // Motor 4
  digitalWrite(MOTOR4_IN1, HIGH);
  digitalWrite(MOTOR4_IN2, LOW);
}


// =====================================================
// RIGHT
// =====================================================

void right() {

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  // Motor 3
  digitalWrite(MOTOR3_IN1, HIGH);
  digitalWrite(MOTOR3_IN2, LOW);

  // Motor 4
  digitalWrite(MOTOR4_IN1, LOW);
  digitalWrite(MOTOR4_IN2, HIGH);
}


// =====================================================
// STOP
// =====================================================

void stopCar() {

  // Motor 1 + Motor 2
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  // Motor 3
  digitalWrite(MOTOR3_IN1, LOW);
  digitalWrite(MOTOR3_IN2, LOW);

  // Motor 4
  digitalWrite(MOTOR4_IN1, LOW);
  digitalWrite(MOTOR4_IN2, LOW);
}
