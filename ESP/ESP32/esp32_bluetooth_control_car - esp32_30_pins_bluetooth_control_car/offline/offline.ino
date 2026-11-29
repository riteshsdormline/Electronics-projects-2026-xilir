
/*
  ESP32 CAM Robot
  Board: ESP32 30-pin Type-C DevKit
  Motor Driver: L293D
  Control: Bluetooth Serial Terminal

  Commands:
    f = Forward
    b = Backward
    l = Left
    r = Right
    s = Stop
    stop = Stop

  Safety:
    Obstacle within 30 cm -> Motors stop, buzzer ON
    Obstacle removed       -> Buzzer OFF, movement resumes
*/

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled!
#endif

BluetoothSerial SerialBT;

String voice;

// =====================================
// PIN CONFIGURATION - ESP32 30-PIN
// =====================================

// L293D motor inputs
#define M1_A 26
#define M1_B 27
#define M2_A 32
#define M2_B 33

// HC-SR04 ultrasonic sensor
#define trigPin 5
#define echoPin 18

// Buzzer
#define buzzer 25

// =====================================
// SETTINGS
// =====================================

const int OBSTACLE_DISTANCE = 30;

const unsigned long TURN_TIME = 1500;
const unsigned long BACK_TIME = 4000;
const unsigned long FORWARD_TIME = 5000;

long duration;
int distance;

enum Motion {
  STOPPED,
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT
};

Motion currentMotion = STOPPED;

// =====================================
// STOP MOTORS
// =====================================

void stopMotors() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

// =====================================
// READ ULTRASONIC SENSOR
// =====================================

int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) {
    return -1;
  }

  return (int)(duration * 0.0343 / 2.0);
}

// =====================================
// OBSTACLE DETECTION
// =====================================

bool obstacleDetected() {
  distance = readDistance();

  if (distance > 0 && distance <= OBSTACLE_DISTANCE) {
    return true;
  }

  return false;
}

// =====================================
// MOTOR MOVEMENT
// =====================================

void moveRobot(Motion direction) {
  switch (direction) {

    case FORWARD:
      digitalWrite(M1_A, HIGH);
      digitalWrite(M1_B, LOW);
      digitalWrite(M2_A, HIGH);
      digitalWrite(M2_B, LOW);
      break;

    case BACKWARD:
      digitalWrite(M1_A, LOW);
      digitalWrite(M1_B, HIGH);
      digitalWrite(M2_A, LOW);
      digitalWrite(M2_B, HIGH);
      break;

    case LEFT:
      digitalWrite(M1_A, LOW);
      digitalWrite(M1_B, HIGH);
      digitalWrite(M2_A, HIGH);
      digitalWrite(M2_B, LOW);
      break;

    case RIGHT:
      digitalWrite(M1_A, HIGH);
      digitalWrite(M1_B, LOW);
      digitalWrite(M2_A, LOW);
      digitalWrite(M2_B, HIGH);
      break;

    default:
      stopMotors();
      break;
  }
}

// =====================================
// BLUETOOTH COMMAND READER
// =====================================

String readBluetoothCommand() {
  String command = SerialBT.readString();
  command.trim();
  command.toLowerCase();
  return command;
}

// =====================================
// TIMED MOVEMENT WITH SAFETY
// =====================================

void runMovement(Motion direction, unsigned long moveTime) {

  unsigned long activeTime = 0;
  currentMotion = direction;

  while (activeTime < moveTime) {

    // Check for obstacle
    if (obstacleDetected()) {

      stopMotors();
      digitalWrite(buzzer, HIGH);

      Serial.println("OBSTACLE DETECTED!");
      SerialBT.println("OBSTACLE DETECTED!");

      // Wait until obstacle is removed
      while (obstacleDetected()) {

        stopMotors();
        digitalWrite(buzzer, HIGH);

        // Allow stop command during safety wait
        if (SerialBT.available()) {

          String cmd = readBluetoothCommand();

          if (cmd == "s" || cmd == "stop") {
            currentMotion = STOPPED;
            stopMotors();
            digitalWrite(buzzer, LOW);

            Serial.println("Robot stopped.");
            SerialBT.println("Robot stopped.");
            return;
          }
        }

        delay(50);
      }

      // Path is clear
      digitalWrite(buzzer, LOW);

      Serial.println("Obstacle removed. Resuming.");
      SerialBT.println("Path clear. Resuming.");

      moveRobot(direction);
    }

    else {

      digitalWrite(buzzer, LOW);
      moveRobot(direction);

      // Count only active movement time
      unsigned long start = millis();
      delay(20);
      activeTime += millis() - start;
    }

    // Stop command during movement
    if (SerialBT.available()) {

      String cmd = readBluetoothCommand();

      if (cmd == "s" || cmd == "stop") {

        currentMotion = STOPPED;
        stopMotors();
        digitalWrite(buzzer, LOW);

        Serial.println("Robot stopped.");
        SerialBT.println("Robot stopped.");
        return;
      }
    }
  }

  currentMotion = STOPPED;
  stopMotors();
  digitalWrite(buzzer, LOW);
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Bluetooth device name
  SerialBT.begin("ESP32 CAM Robot");
  SerialBT.setTimeout(30);

  pinMode(M1_A, OUTPUT);
  pinMode(M1_B, OUTPUT);
  pinMode(M2_A, OUTPUT);
  pinMode(M2_B, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);

  digitalWrite(trigPin, LOW);
  digitalWrite(buzzer, LOW);

  stopMotors();

  Serial.println("ESP32 CAM Robot Ready");
  Serial.println("Bluetooth name: ESP32 CAM Robot");
  Serial.println("f=Forward, b=Backward, l=Left, r=Right, s=Stop");

  SerialBT.println("Robot Ready");
  SerialBT.println("f=Forward, b=Backward, l=Left, r=Right, s=Stop");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Safety check while robot is idle
  if (obstacleDetected()) {
    stopMotors();
    currentMotion = STOPPED;
    digitalWrite(buzzer, HIGH);
  }
  else {
    digitalWrite(buzzer, LOW);
  }

  // Receive Bluetooth command
  if (SerialBT.available()) {

    voice = readBluetoothCommand();

    Serial.print("Received: ");
    Serial.println(voice);

    if (voice == "f") {
      runMovement(FORWARD, FORWARD_TIME);
    }
    else if (voice == "b") {
      runMovement(BACKWARD, BACK_TIME);
    }
    else if (voice == "l") {
      runMovement(LEFT, TURN_TIME);
    }
    else if (voice == "r") {
      runMovement(RIGHT, TURN_TIME);
    }
    else if (voice == "s" || voice == "stop") {
      currentMotion = STOPPED;
      stopMotors();
      digitalWrite(buzzer, LOW);
    }
    else {
      Serial.println("Unknown command");
    }

    voice = "";
  }

  delay(20);
}
