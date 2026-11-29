
#include <LiquidCrystal.h>

// =====================================
// LCD CONFIGURATION
// RS, E, D4, D5, D6, D7
// =====================================

LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// =====================================
// SENSOR PINS
// =====================================

#define MQ3_PIN A0

#define TRIG_PIN 2
#define ECHO_PIN 3

// =====================================
// L298N MOTOR PINS
// =====================================

#define MOTOR_IN1 4
#define MOTOR_IN2 5

// =====================================
// SETTINGS
// =====================================

#define DISTANCE_LIMIT 20.0

int mq3Value = 0;
float distance = -1;

// =====================================
// MOTOR FUNCTIONS
// =====================================

void motorForward() {
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);
}

void motorStop() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
}

// =====================================
// ULTRASONIC FUNCTION
// =====================================

float getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  float cm = duration * 0.0343 / 2.0;

  return cm;
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(9600);

  lcd.begin(16, 2);

  pinMode(MQ3_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  motorStop();

  lcd.setCursor(0, 0);
  lcd.print("Distance Motor");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(2000);

  lcd.clear();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Read MQ-3 sensor
  mq3Value = analogRead(MQ3_PIN);

  // Read ultrasonic sensor
  distance = getDistance();

  // =================================
  // AUTOMATIC MOTOR CONTROL
  // =================================

  if (distance > DISTANCE_LIMIT) {

    motorForward();

  }

  else {

    motorStop();

  }

  // =================================
  // LCD LINE 1 - MQ3 READING
  // =================================

  lcd.setCursor(0, 0);

  lcd.print("MQ3: ");
  lcd.print(mq3Value);
  lcd.print("      ");

  // =================================
  // LCD LINE 2 - DISTANCE
  // =================================

  lcd.setCursor(0, 1);

  if (distance < 0) {

    lcd.print("Dist: No Echo  ");

  }

  else {

    lcd.print("Dist:");
    lcd.print(distance, 1);
    lcd.print(" cm   ");

  }

  // =================================
  // SERIAL MONITOR
  // =================================

  Serial.print("MQ3: ");
  Serial.print(mq3Value);

  Serial.print(" | Distance: ");

  if (distance < 0) {

    Serial.print("No Echo");

  }

  else {

    Serial.print(distance);
    Serial.print(" cm");

  }

  Serial.print(" | Motor: ");

  if (distance > DISTANCE_LIMIT) {

    Serial.println("FORWARD");

  }

  else {

    Serial.println("STOP");

  }

  delay(300);
}
