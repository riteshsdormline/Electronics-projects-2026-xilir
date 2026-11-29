00// ==========================================
// 4-SIDE INTELLIGENT OBSTACLE BRAKING ROBOT
// Arduino Uno + 4x HC-SR04 + L293D + Buzzer
// ==========================================

// Buzzer Pin
const int BUZZER_PIN = 4;

// L293D Motor Driver Pins
#define ENA 5
#define IN1 7
#define IN2 8
#define ENB 6
#define IN3 9
#define IN4 10

// Ultrasonic Sensor Pins
// 1. Front Sensor
const int trigFront = A0;
const int echoFront = A1;

// 2. Back Sensor
const int trigBack = A2;
const int echoBack = A3;

// 3. Left Sensor
const int trigLeft = A4;
const int echoLeft = A5;

// 4. Right Sensor
const int trigRight = 11;
const int echoRight = 12;

// Distance Thresholds (in cm)
const int FRONT_THRESHOLD = 20;
const int SIDE_BACK_THRESHOLD = 5;
const int MOTOR_SPEED = 200;

// Readings
long frontDist = -1, backDist = -1, leftDist = -1, rightDist = -1;
bool obstacleDetected = false;

// Timing variables
unsigned long lastDistanceCheck = 0;
const unsigned long DISTANCE_INTERVAL = 60; // ms

// ==========================================
// MOTOR CONTROL
// ==========================================

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

// ==========================================
// ULTRASONIC DISTANCE MEASUREMENT
// ==========================================

long measureDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000); // 25ms timeout (~400cm max)

  if (duration == 0) {
    return -1; // No echo / out of range
  }
  return duration * 0.0343 / 2;
}

void readAllSensors() {
  frontDist = measureDistance(trigFront, echoFront);
  backDist  = measureDistance(trigBack, echoBack);
  leftDist  = measureDistance(trigLeft, echoLeft);
  rightDist = measureDistance(trigRight, echoRight);

  // Check if any sensor breaches its specific safety threshold
  bool frontTriggered = (frontDist != -1 && frontDist <= FRONT_THRESHOLD);
  bool backTriggered  = (backDist != -1 && backDist <= SIDE_BACK_THRESHOLD);
  bool leftTriggered  = (leftDist != -1 && leftDist <= SIDE_BACK_THRESHOLD);
  bool rightTriggered = (rightDist != -1 && rightDist <= SIDE_BACK_THRESHOLD);

  obstacleDetected = (frontTriggered || backTriggered || leftTriggered || rightTriggered);
}

// ==========================================
// SETUP
// ==========================================

void setup() {
  Serial.begin(9600);

  // Initialize Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize Motor Pins
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Initialize Ultrasonic Sensor Pins
  pinMode(trigFront, OUTPUT); pinMode(echoFront, INPUT);
  pinMode(trigBack, OUTPUT);  pinMode(echoBack, INPUT);
  pinMode(trigLeft, OUTPUT);  pinMode(echoLeft, INPUT);
  pinMode(trigRight, OUTPUT); pinMode(echoRight, INPUT);

  stopMotors();

  Serial.println("=========================================");
  Serial.println("4-SIDE INTELLIGENT BRAKING ROBOT READY");
  Serial.println("Front Threshold: 20cm | Back/Left/Right: 5cm");
  Serial.println("=========================================");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {
  // Periodically check sensors to maintain responsiveness
  if (millis() - lastDistanceCheck >= DISTANCE_INTERVAL) {
    lastDistanceCheck = millis();
    readAllSensors();
  }

  // Autonomous Braking & Buzzer Logic
  if (obstacleDetected) {
    stopMotors();
    digitalWrite(BUZZER_PIN, HIGH); // Turn buzzer ON

    // Debug print
    Serial.print("OBSTACLE DETECTED! [F:");
    Serial.print(frontDist);
    Serial.print("cm | B:");
    Serial.print(backDist);
    Serial.print("cm | L:");
    Serial.print(leftDist);
    Serial.print("cm | R:");
    Serial.print(rightDist);
    Serial.println("cm] -> STOPPED & BUZZER ON");
  } else {
    moveForward();
    digitalWrite(BUZZER_PIN, LOW);  // Turn buzzer OFF

    Serial.println("Path Clear -> Moving Forward");
  }
}
