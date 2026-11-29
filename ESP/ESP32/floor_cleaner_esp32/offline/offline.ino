
#include "BluetoothSerial.h"
#include <ESP32Servo.h>

BluetoothSerial SerialBT;

// -------------------------
// Motor Driver 1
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
#define M 16
#define N 17

// -------------------------
// Motor 4 / Relay control
// -------------------------
#define X 18
#define Y 19

// -------------------------
// DC FAN
// -------------------------
#define FAN_PIN 21

// -------------------------
// SERVO 1 - EXISTING
// -------------------------
#define SERVO_PIN 22
Servo myServo;

// >>> NEW SERVO 2 CODE: GPIO 23 <<<
#define SERVO2_PIN 23
Servo myServo2;
// >>> END NEW SERVO 2 CODE <<<

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(M, OUTPUT);
  pinMode(N, OUTPUT);

  pinMode(X, OUTPUT);
  pinMode(Y, OUTPUT);

  pinMode(FAN_PIN, OUTPUT);

  // Starting state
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

  // SERVO 1
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(90);

  // >>> NEW SERVO 2 CODE: INITIALIZATION <<<
  myServo2.setPeriodHertz(50);
  myServo2.attach(SERVO2_PIN, 500, 2500);
  myServo2.write(90);
  // >>> END NEW SERVO 2 CODE <<<

  // Bluetooth
  SerialBT.begin("Floor Cleaner");
  Serial.begin(115200);

  Serial.println("Floor Cleaner Bluetooth Ready");
  Serial.println("F = Forward | B = Backward");
  Serial.println("L = Left | R = Right | S = Stop");
  Serial.println("M = Motor 3 ON | N = Motor 3 OFF");
  Serial.println("X = GPIO18 HIGH, GPIO19 LOW");
  Serial.println("Y = GPIO18 LOW, GPIO19 HIGH");
  Serial.println("D = Fan HIGH | E = Fan LOW");

  // SERVO 1 COMMANDS
  Serial.println("Servo 1: A=0, C=90, V=180");

  // >>> NEW SERVO 2 CODE: COMMAND HELP <<<
  Serial.println("Servo 2: G=0, H=90, I=180");
  // >>> END NEW SERVO 2 CODE <<<
}

void loop() {
  if (SerialBT.available()) {
    char command = SerialBT.read();
    command = toupper(command);

    // CAR MOVEMENT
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

    // MOTOR 3
    else if (command == 'M') {
      digitalWrite(M, HIGH);
      digitalWrite(N, LOW);
    }
    else if (command == 'N') {
      digitalWrite(M, LOW);
      digitalWrite(N, HIGH);
    }

    // MOTOR 4 / RELAY CONTROL
    else if (command == 'X') {
      digitalWrite(X, HIGH);
      digitalWrite(Y, LOW);
    }
    else if (command == 'Y') {
      digitalWrite(X, LOW);
      digitalWrite(Y, HIGH);
    }

    // DC FAN
    else if (command == 'D') {
      digitalWrite(FAN_PIN, HIGH);
    }
    else if (command == 'E') {
      digitalWrite(FAN_PIN, LOW);
    }

    // SERVO 1 - GPIO 22
    else if (command == 'A') {
      myServo.write(0);
    }
    else if (command == 'C') {
      myServo.write(90);
    }
    else if (command == 'V') {
      myServo.write(180);
    }

    // >>> NEW SERVO 2 CODE: GPIO 23 <<<
    else if (command == 'G') {
      myServo2.write(0);
    }
    else if (command == 'H') {
      myServo2.write(90);
    }
    else if (command == 'I') {
      myServo2.write(180);
    }
    // >>> END NEW SERVO 2 CODE <<<
  }
}

// FORWARD
void forward() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// BACKWARD
void backward() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// LEFT
void left() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// RIGHT
void right() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// STOP
void stopCar() {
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
}
