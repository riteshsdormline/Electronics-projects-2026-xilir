/*
  Bluetooth AI Robot by Team 9
  ESP32 (38-pin) — voice control + ultrasonic safety stop
*/

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to enable it
#endif

BluetoothSerial SerialBT;

String voice;

// Motor pins (L298N / similar)
#define M1_A 16   // was Arduino pin 2
#define M1_B 17   // was Arduino pin 3
#define M2_A 18   // was Arduino pin 4
#define M2_B 19   // was Arduino pin 5

// Ultrasonic + buzzer
#define trigPin 32
#define echoPin 33
#define buzzer  25

long duration;
int distance;

void stopMotors()
{
  digitalWrite(M1_A, LOW);
  digitalWrite(M1_B, LOW);
  digitalWrite(M2_A, LOW);
  digitalWrite(M2_B, LOW);
}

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
    Serial.println("Obstacle Detected!");
    SerialBT.println("Obstacle Detected!");
    return true;
  }

  digitalWrite(buzzer, LOW);
  return false;
}

void setup()
{
  Serial.begin(115200);
  SerialBT.begin("BT AI Robot Team9");  // phone sees this name
  Serial.println("Bluetooth AI Robot by Team 9");
  Serial.println("Bluetooth started. Pair and send: forward / back / left / right / stop");

  pinMode(M1_A, OUTPUT);
  pinMode(M1_B, OUTPUT);
  pinMode(M2_A, OUTPUT);
  pinMode(M2_B, OUTPUT);
  stopMotors();

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);
  digitalWrite(buzzer, LOW);

  delay(1000);
}

void loop()
{
  // -------- Ultrasonic Check (Always Running) --------
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 20000);
  distance = duration * 0.034 / 2;

  // -------- Safety Stop --------
  if (distance > 0 && distance < 30)
  {
    stopMotors();
    digitalWrite(buzzer, HIGH);
  }
  else
  {
    digitalWrite(buzzer, LOW);
  }

  // -------- Voice Control (Bluetooth) --------
  if (SerialBT.available() > 0)
  {
    delay(10);
   rintln(voice);

    if (voice == "right")
    {
      unsigned lo voice = SerialBT.readString();
    voice.trim();
    voice.toLowerCase();

    Serial.println(voice);
    SerialBT.png start = millis();
      while (millis() - start < 1500)
      {
        if (checkObstacle()) break;
        digitalWrite(M1_A, HIGH);
        digitalWrite(M1_B, LOW);
        digitalWrite(M2_A, LOW);
        digitalWrite(M2_B, HIGH);
      }
    }

    if (voice == "left")
    {
      unsigned long start = millis();
      while (millis() - start < 1500)
      {
        if (checkObstacle()) break;
        digitalWrite(M1_A, LOW);
        digitalWrite(M1_B, HIGH);
        digitalWrite(M2_A, HIGH);
        digitalWrite(M2_B, LOW);
      }
    }

    if (voice == "back")
    {
      unsigned long start = millis();
      while (millis() - start < 4000)
      {
        if (checkObstacle()) break;
        digitalWrite(M1_A, LOW);
        digitalWrite(M1_B, HIGH);
        digitalWrite(M2_A, LOW);
        digitalWrite(M2_B, HIGH);
      }
    }

    if (voice == "forward")
    {
      unsigned long start = millis();
      while (millis() - start < 5000)
      {
        if (checkObstacle()) break;
        digitalWrite(M1_A, HIGH);
        digitalWrite(M1_B, LOW);
        digitalWrite(M2_A, HIGH);
        digitalWrite(M2_B, LOW);
      }
    }

    if (voice == "stop")
    {
      stopMotors();
    }

    // Stop after every command
    stopMotors();

    voice = "";
    delay(200);
  }
}
