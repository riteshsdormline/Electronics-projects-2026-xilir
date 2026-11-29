// Motor Driver (L293D) Pins
const int leftMotorForward = 2;
const int leftMotorBackward = 3;
const int rightMotorForward = 4;
const int rightMotorBackward = 5;

// Sensor & Relay Pins
const int irSensorPin = A0;
const int relayPin = A1;

// Most standard IR sensors output LOW (0) when an object/flame is detected.
// Change this to HIGH if your specific sensor outputs HIGH on detection.
const int DETECTED = LOW;

// Most 5V relay modules are Active-LOW (LOW turns it ON, HIGH turns it OFF).
// Swap LOW and HIGH below if your relay is Active-HIGH.
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

void setup() {
  // Set motor pins as outputs
  pinMode(leftMotorForward, OUTPUT);
  pinMode(leftMotorBackward, OUTPUT);
  pinMode(rightMotorForward, OUTPUT);
  pinMode(rightMotorBackward, OUTPUT);

  // Set sensor as input and relay as output
  pinMode(irSensorPin, INPUT);
  pinMode(relayPin, OUTPUT);

  // Ensure the pump/fan relay starts turned OFF
  digitalWrite(relayPin, RELAY_OFF);
}

void loop() {
  // Read the IR sensor on A0
  int sensorState = digitalRead(irSensorPin);

  if (sensorState == DETECTED) {
    // 1. Object/Fire detected: Stop the car immediately
    stopCar();

    // 2. Turn ON the water pump/fan via relay
    digitalWrite(relayPin, RELAY_ON);

    // 3. Keep spraying until the object/fire is no longer detected
    while (digitalRead(irSensorPin) == DETECTED) {
      delay(50); // Small delay for stability
    }

    // 4. Object/Fire cleared: Turn OFF the relay
    digitalWrite(relayPin, RELAY_OFF);
    delay(500); // Brief pause before resuming movement
  }
  else {
    // No obstacle/fire: Keep relay OFF and drive forward
    digitalWrite(relayPin, RELAY_OFF);
    moveForward();
  }
}

// --- Movement Functions ---

void moveForward() {
  digitalWrite(leftMotorForward, HIGH);
  digitalWrite(leftMotorBackward, LOW);
  digitalWrite(rightMotorForward, HIGH);
  digitalWrite(rightMotorBackward, LOW);
}

void stopCar() {
  digitalWrite(leftMotorForward, LOW);
  digitalWrite(leftMotorBackward, LOW);
  digitalWrite(rightMotorForward, LOW);
  digitalWrite(rightMotorBackward, LOW);
}
