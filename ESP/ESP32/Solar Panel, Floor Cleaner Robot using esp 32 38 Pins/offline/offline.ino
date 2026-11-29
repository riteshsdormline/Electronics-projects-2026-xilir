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
// M = GPIO 16 -> ON
// N = GPIO 17 -> OFF
// -------------------------
#define M 16
#define N 17


// -------------------------
// Motor 4
// X = GPIO 18 -> ON
// Y = GPIO 19 -> OFF
// -------------------------
#define X 18
#define Y 19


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


  // Motor 3 control pins
  pinMode(M, OUTPUT);
  pinMode(N, OUTPUT);


  // Motor 4 control pins
  pinMode(X, OUTPUT);
  pinMode(Y, OUTPUT);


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

  digitalWrite(M, LOW);
  digitalWrite(N, LOW);

  digitalWrite(X, LOW);
  digitalWrite(Y, LOW);

  digitalWrite(FAN_PIN, HIGH);


  // Bluetooth
  SerialBT.begin("Solar Cleaner");

  Serial.begin(115200);

  Serial.println("SEED SPRAER Bluetooth Car Ready");
  Serial.println("Everything OFF at startup");

  Serial.println("F = Forward");
  Serial.println("B = Backward");
  Serial.println("L = Left");
  Serial.println("R = Right");
  Serial.println("S = Stop");

  Serial.println("M = Motor 3 ON");
  Serial.println("N = Motor 3 OFF");

  Serial.println("X = Motor 4 ON");
  Serial.println("Y = Motor 4 OFF");

  Serial.println("D = Fan ON");
  Serial.println("E = Fan OFF");
}


void loop() {

  if (SerialBT.available()) {

    char command = SerialBT.read();

    // Convert lowercase to uppercase
    command = toupper(command);


    // =====================================================
    // CAR MOVEMENT
    // =====================================================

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


    // =====================================================
    // MOTOR 3
    // =====================================================

    else if (command == 'M') {

      // Motor 3 ON
      digitalWrite(M, HIGH);

      // N is OFF
      digitalWrite(N, LOW);
    }

    else if (command == 'N') {

      // Motor 3 OFF
      digitalWrite(M, LOW);

      digitalWrite(N, HIGH);
    }


    // =====================================================
    // MOTOR 4
    // =====================================================

    else if (command == 'X') {

      // Motor 4 ON
      digitalWrite(X, HIGH);

      // Y is OFF
      digitalWrite(Y, LOW);
    }

    else if (command == 'Y') {

      // Motor 4 OFF
      digitalWrite(X, LOW);

      digitalWrite(Y, HIGH);
    }


    // =====================================================
    // DC FAN
    // =====================================================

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
  digitalWrite(M, LOW);
  digitalWrite(N, LOW);
\
  // Motor 4
  digitalWrite(X, LOW);
  digitalWrite(Y, LOW);
}
