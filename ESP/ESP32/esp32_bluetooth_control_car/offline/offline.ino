
/*
  ESP32 CAM Robot
  ESP32 38-pin — Bluetooth Voice Control
  Motor Driver: L293D
  Ultrasonic Safety: Stop within 30 cm
  Buzzer: ON until obstacle is removed
*/

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled!
#endif

BluetoothSerial SerialBT;

String voice;

// L293D motor pins
#define M1_A 16
#define M1_B 17
#define M2_A 18
#define M2_B 19

// Ultrasonic sensor and buzzer
#define trigPin 32
#define echoPin 33
#define buzzer  25

const int OBSTACLE_DISTANCE = 30;

long duration;
int distance;

// Movement time limits
const unsigned long TURN_TIME = 1500;
const unsigned long BACK_TIME = 4000;
const unsigned long FORWARD_TIME = 5000;

enum Motion {
  STOPPED,
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT
};

Motion currentMotion = STOPPED;

// ------------------------------------
// Stop all motors
// ------------------------------------
void stopMotors() {
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

// ------------------------------------
// Read ultrasonic distance
// ------------------------------------
int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) {
    return -1; // No echo received
  }

  return (int)(duration * 0.0343 / 2.0);
}

// ------------------------------------
// Check for obstacle
// ------------------------------------
bool obstacleDetected() {
  int d = readDistance();

  if (d > 0 && d <= OBSTACLE_DISTANCE) {
    return true;
  }

  return false;
}

// ------------------------------------
// Apply movement direction
// ------------------------------------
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

// ------------------------------------
// Read Bluetooth commands
// ------------------------------------
String readBluetoothCommand() {
  String command = SerialBT.readString();
  command.trim();
  command.toLowerCase();
  return command;
}

// ------------------------------------
// Timed movement with obstacle safety
// ------------------------------------
void runMovement(Motion direction, unsigned long moveTime) {
  unsigned long activeTime = 0;

  currentMotion = direction;

  while (activeTime < moveTime) {

    // Check obstacle before moving
    if (obstacleDetected()) {
      stopMotors();
      digitalWrite(buzzer, HIGH);

      Serial.println("OBSTACLE! Robot stopped.");
      SerialBT.println("OBSTACLE! Robot stopped.");

      // Stay stopped and sound buzzer until path is clear
      while (obstacleDetected()) {
        stopMotors();
        digitalWrite(buzzer, HIGH);

        // Allow the STOP command even while blocked
        if (SerialBT.available()) {
          String cmd = readBluetoothCommand();

          if (cmd == "stop") {
            currentMotion = STOPPED;
            stopMotors();
            digitalWrite(buzzer, LOW);

            Serial.println("Robot stopped by command.");
            return;
          }
        }

        delay(50);
      }

      // Obstacle removed
      digitalWrite(buzzer, LOW);

      Serial.println("Path clear. Resuming movement.");
      SerialBT.println("Path clear. Resuming movement.");

      // Resume the same direction
      moveRobot(direction);
    }
    else {
      digitalWrite(buzzer, LOW);
      moveRobot(direction);

      // Count only time when the robot is free to move
      unsigned long start = millis();
      delay(20);
      activeTime += millis() - start;
    }

    // Stop command can interrupt normal movement
    if (SerialBT.available()) {
      String cmd = readBluetoothCommand();

      if (cmd == "stop") {
        currentMotion = STOPPED;
        stopMotors();
        digitalWrite(buzzer, LOW);

        Serial.println("Robot stopped by command.");
        return;
      }
    }
  }

  currentMotion = STOPPED;
  stopMotors();
  digitalWrite(buzzer, LOW);
}

// ------------------------------------
// Setup
// ------------------------------------
void setup() {
  Serial.begin(115200);

  // Bluetooth device name
  SerialBT.begin("ESP32 CAM Robot");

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
  Serial.println(
    "Commands: forward, back, left, right, stop"
  );

  SerialBT.println("Robot ready.");
  SerialBT.println("Send: forward, back, left, right, stop");
}

// ------------------------------------
// Main loop
// ------------------------------------
void loop() {

  // Safety check also runs when the robot is idle
  if (obstacleDetected()) {
    stopMotors();
    currentMotion = STOPPED;
    digitalWrite(buzzer, HIGH);
  } else {
    digitalWrite(buzzer, LOW);
  }

  // Process Bluetooth command
  if (SerialBT.available()) {
    voice = readBluetoothCommand();

    Serial.print("Command: ");
    Serial.println(voice);

    if (voice == "forward") {
      runMovement(FORWARD, FORWARD_TIME);
    }
    else if (voice == "back" || voice == "backward") {
      runMovement(BACKWARD, BACK_TIME);
    }
    else if (voice == "left") {
      runMovement(LEFT, TURN_TIME);
    }
    else if (voice == "right") {
      runMovement(RIGHT, TURN_TIME);
    }
    else if (voice == "stop") {
      currentMotion = STOPPED;
      stopMotors();
      digitalWrite(buzzer, LOW);
    }

    voice = "";
  }

  delay(20);
}
