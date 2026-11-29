
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled!
#endif

BluetoothSerial SerialBT;

// Motor pins (L293D)
#define M1_A 27
#define M1_B 26
#define M2_A 33
#define M2_B 32

// Ultrasonic + buzzer
#define trigPin 4
#define echoPin 5
#define buzzer 25

long duration;
int distance;

// Stop motors
void stopMotors()
{
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

// Motor control
void moveForward()
{
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

void moveBackward()
{
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

void turnRight()
{
  digitalWrite(M1_A, HIGH);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, HIGH);
}

void turnLeft()
{
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, HIGH);
  digitalWrite(M2_A, HIGH);
  digitalWrite(M2_B, LOW);
}

// Ultrasonic distance check
bool checkObstacle()
{
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 20000);
  distance = duration * 0.034 / 2;

  if (distance > 0 && distance < 30)
  {
    stopMotors();
    digitalWrite(buzzer, HIGH);
    return true;
  }

  digitalWrite(buzzer, LOW);
  return false;
}

void setup()
{
  Serial.begin(115200);

  SerialBT.begin("ESP32 CAM Robot");

  pinMode(M1_A, OUTPUT);
  pinMode(M1_B, OUTPUT);
  pinMode(M2_A, OUTPUT);
  pinMode(M2_B, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);

  digitalWrite(buzzer, LOW);
  stopMotors();

  Serial.println("ESP32 CAM Robot Ready");
  Serial.println("Commands: f, b, l, r, s");
}

void loop()
{
  // Read Bluetooth commands immediately
  while (SerialBT.available())
  {
    char command = SerialBT.read();

    if (command >= 'A' && command <= 'Z')
    {
      command += 32;
    }

    Serial.println(command);

    switch (command)
    {
      case 'f':
        moveForward();
        break;

      case 'b':
        moveBackward();
        break;

      case 'l':
        turnLeft();
        break;

      case 'r':
        turnRight();
        break;

      case 's':
        stopMotors();
        break;
    }
  }

  // Continuous obstacle protection
  static unsigned long lastCheck = 0;

  if (millis() - lastCheck >= 50)
  {
    lastCheck = millis();

    checkObstacle();
  }
}
