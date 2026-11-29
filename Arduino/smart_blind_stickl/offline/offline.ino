
const int buttonPin = 2;
const int buzzerPin = 3;

const int trigPin = 6;
const int echoPin = 7;

bool systemOn = false;

int lastButtonState = HIGH;
int buttonState = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(buzzerPin, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  digitalWrite(buzzerPin, LOW);

  Serial.begin(9600);
}

void loop() {

  // -------------------------
  // BUTTON TOGGLE
  // -------------------------

  int reading = digitalRead(buttonPin);

  // Button state changed
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  // Wait for debounce
  if ((millis() - lastDebounceTime) > debounceDelay) {

    if (reading != buttonState) {
      buttonState = reading;

      // Button pressed
      if (buttonState == LOW) {

        // Toggle system
        systemOn = !systemOn;

        // Turn buzzer OFF immediately when system is turned OFF
        if (!systemOn) {
          digitalWrite(buzzerPin, LOW);
        }

        Serial.print("System: ");
        Serial.println(systemOn ? "ON" : "OFF");
      }
    }
  }

  lastButtonState = reading;


  // -------------------------
  // SYSTEM OFF
  // -------------------------

  if (!systemOn) {
    digitalWrite(buzzerPin, LOW);
    return;
  }


  // -------------------------
  // HC-SR04
  // -------------------------

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  // If no echo received
  if (duration == 0) {
    digitalWrite(buzzerPin, LOW);
    return;
  }

  float distance = duration * 0.0343 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");


  // -------------------------
  // BUZZER
  // -------------------------

  if (distance > 0 && distance <= 20) {
    digitalWrite(buzzerPin, HIGH);
  } else {
    digitalWrite(buzzerPin, LOW);
  }

  delay(50);
}
