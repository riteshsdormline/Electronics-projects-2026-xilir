// Line Follower Car - 2 IR Sensors + L298N

// Motor pins
#define ENA 5
#define IN1 6
#define IN2 7
#define ENB 9
#define IN3 10
#define IN4 11

// IR Sensor pins
#define LEFT_IR  A0
#define RIGHT_IR A1

// Motor speed (0-255)
int speed = 160;   // Adjust according to your motors

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(LEFT_IR, INPUT);
  pinMode(RIGHT_IR, INPUT);

  Serial.begin(9600);
}

void loop() {
  int left  = digitalRead(LEFT_IR);
  int right = digitalRead(RIGHT_IR);

  // Print values for debugging
  Serial.print("Left: ");
  Serial.print(left);
  Serial.print("  Right: ");
  Serial.println(right);

  // Logic
  if (left == 0 && right == 0) {
    // Both on black line → Forward
    forward();
  }
  else if (left == 0 && right == 1) {
    // Left on black, Right on white → Turn Left
    turnLeft();
  }
  else if (left == 1 && right == 0) {
    // Left on white, Right on black → Turn Right
    turnRight();
  }
  else {
    // Both on white → Stop or reverse slightly
    stopMotors();
  }

  delay(10);
}

// ===== Motor Functions =====
void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
}

void turnLeft() {
  digitalWrite(IN1, LOW);   // Left motor stop or reverse
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);  // Right motor forward
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, speed);
}

void turnRight() {
  digitalWrite(IN1, HIGH);  // Left motor forward
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);   // Right motor stop
  digitalWrite(IN4, LOW);
  analogWrite(ENA, speed);
  analogWrite(ENB, 0);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void reverse() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
}
