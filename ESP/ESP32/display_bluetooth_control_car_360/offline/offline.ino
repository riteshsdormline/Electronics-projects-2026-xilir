
#include "BluetoothSerial.h"
#include <LiquidCrystal.h>
#include <ctype.h>

// =====================================
// ESP32 BLUETOOTH CONTROL CAR + LCD
// + ULTRASONIC SENSOR + BUZZER
// =====================================

BluetoothSerial SerialBT;

// LCD pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(19, 22, 18, 21, 4, 5);

// L293D Motor Driver Pins
#define MOTOR1_IN1 27
#define MOTOR1_IN2 26
#define MOTOR2_IN1 33
#define MOTOR2_IN2 32

// HC-SR04 Ultrasonic Sensor
#define TRIG_PIN 13
#define ECHO_PIN 14

// Active Buzzer
#define BUZZER_PIN 25

char bt;

const int OBSTACLE_DISTANCE = 20;

int distance = 0;
const char *carStatus = "STOPPED";

unsigned long lastSensorTime = 0;
unsigned long lastBuzzerTime = 0;

bool buzzerState = false;

// =====================================
// MOTOR CONTROL FUNCTIONS
// =====================================

void forward() {
  digitalWrite(MOTOR1_IN1, HIGH);
  digitalWrite(MOTOR1_IN2, LOW);

  digitalWrite(MOTOR2_IN1, HIGH);
  digitalWrite(MOTOR2_IN2, LOW);
}

void backward() {
  digitalWrite(MOTOR1_IN1, LOW);
  digitalWrite(MOTOR1_IN2, HIGH);

  digitalWrite(MOTOR2_IN1, LOW);
  digitalWrite(MOTOR2_IN2, HIGH);
}

void left() {
  digitalWrite(MOTOR1_IN1, LOW);
  digitalWrite(MOTOR1_IN2, HIGH);

  digitalWrite(MOTOR2_IN1, HIGH);
  digitalWrite(MOTOR2_IN2, LOW);
}

void right() {
  digitalWrite(MOTOR1_IN1, HIGH);
  digitalWrite(MOTOR1_IN2, LOW);

  digitalWrite(MOTOR2_IN1, LOW);
  digitalWrite(MOTOR2_IN2, HIGH);
}

void stopCar() {
  digitalWrite(MOTOR1_IN1, LOW);
  digitalWrite(MOTOR1_IN2, LOW);

  digitalWrite(MOTOR2_IN1, LOW);
  digitalWrite(MOTOR2_IN2, LOW);
}

// =====================================
// LCD DISPLAY FUNCTION
// =====================================

void displayStatus() {

  lcd.setCursor(0, 0);

  if (distance > 0) {
    lcd.print("Dist: ");
    lcd.print(distance);
    lcd.print(" cm       ");
  }
  else {
    lcd.print("Dist: No echo  ");
  }

  lcd.setCursor(0, 1);
  lcd.print("Status: ");
  lcd.print(carStatus);
  lcd.print(" ");
}

// =====================================
// ULTRASONIC DISTANCE FUNCTION
// =====================================

void readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000);

  if (duration == 0) {
    distance = 0;
  }
  else {
    distance = (duration * 0.0343) / 2;
  }

  displayStatus();

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
}

// =====================================
// BUZZER FUNCTION
// =====================================

void updateBuzzer() {

  unsigned long currentTime = millis();

  if (distance > 0 && distance <= OBSTACLE_DISTANCE) {

    if (currentTime - lastBuzzerTime >= 200) {

      lastBuzzerTime = currentTime;
      buzzerState = !buzzerState;

      digitalWrite(BUZZER_PIN, buzzerState);
    }

  }
  else {

    buzzerState = false;
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Motor pins
  pinMode(MOTOR1_IN1, OUTPUT);
  pinMode(MOTOR1_IN2, OUTPUT);
  pinMode(MOTOR2_IN1, OUTPUT);
  pinMode(MOTOR2_IN2, OUTPUT);

  stopCar();

  // Ultrasonic pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // LCD initialization
  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("Bluetooth Car");

  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // Bluetooth initialization
  SerialBT.begin("ESP32_CAR");

  delay(1000);

  lcd.clear();

  carStatus = "STOPPED";
  displayStatus();

  Serial.println("Bluetooth Car Ready");
  Serial.println("Device: ESP32_CAR");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Bluetooth commands
  if (SerialBT.available()) {

    bt = SerialBT.read();

    if (bt == '\n' || bt == '\r') {
      return;
    }

    bt = tolower(bt);

    switch (bt) {

      case 'f':
        forward();
        carStatus = "FORWARD";
        Serial.println("Forward");
        break;

      case 'b':
        backward();
        carStatus = "BACKWARD";
        Serial.println("Backward");
        break;

      case 'l':
        left();
        carStatus = "LEFT";
        Serial.println("Left");
        break;

      case 'r':
        right();
        carStatus = "RIGHT";
        Serial.println("Right");
        break;

      case 's':
        stopCar();
        carStatus = "STOPPED";
        Serial.println("Stopped");
        break;

      default:
        break;
    }

    displayStatus();
  }

  // Read ultrasonic sensor every 100ms
  if (millis() - lastSensorTime >= 100) {

    lastSensorTime = millis();

    readDistance();
  }

  // Update buzzer
  updateBuzzer();
}
