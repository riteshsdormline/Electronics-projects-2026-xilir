// HC-SR04 Ultrasonic Sensor Pins
const int trigPin = 6;
const int echoPin = 7;

// L293D Motor Driver Pins
const int motor1Pin1 = 2; // IN1
const int motor1Pin2 = 3; // IN2
const int motor2Pin1 = 4; // IN3
const int motor2Pin2 = 5; // IN4

// Distance threshold in centimeters
const int safeDistance = 30;

void setup() {
  // Initialize serial monitor for debugging
  Serial.begin(9600);

  // Configure sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Configure motor driver pins as outputs
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(motor2Pin1, OUTPUT);
  pinMode(motor2Pin2, OUTPUT);
}

void loop() {
  int distance = getDistance();

  // Debug output
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Intelligent Braking Logic
  if (distance > 0 && distance <= safeDistance) {
    // Obstacle detected within 30cm -> Stop the car
    stopCar();
    Serial.println("Obstacle within 30cm! Stopping car...");
  } else {
    // Path is clear -> Proceed forward
    moveForward();
    Serial.println("Path clear. Moving forward.");
  }

  delay(50); // Short stabilization delay
}

// Function to measure distance using the HC-SR04 sensor
int getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  int distance = duration * 0.034 / 2; // Convert time to distance (cm)
  return distance;
}

// Function to drive the car forward
void moveForward() {
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  digitalWrite(motor2Pin1, HIGH);
  digitalWrite(motor2Pin2, LOW);
}

// Function to stop the car
void stopCar() {
  digitalWrite(motor1Pin1, LOW);
  digitalWrite(motor1Pin2, LOW);
  digitalWrite(motor2Pin1, LOW);
  digitalWrite(motor2Pin2, LOW);
}
