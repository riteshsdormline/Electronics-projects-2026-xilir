
#include <ESP32Servo.h>
#include "BluetoothSerial.h"
#include <ctype.h>

// =====================================
// AGRI BOT - ESP32 Type-C 38-pin
// Control via Bluetooth Serial Terminal
// =====================================

BluetoothSerial SerialBT;

Servo myservo;    // Drill up/down - GPIO 23
Servo myservo1;   // Seed mechanism   - GPIO 22
Servo myservo2;   // Plough mechanism - GPIO 12

char bt;

// =====================================
// L293D #1 - VEHICLE MOTOR DRIVER
// =====================================

const int MOTOR_1 = 27;  // IN1
const int MOTOR_2 = 26;  // IN2
const int MOTOR_3 = 33;  // IN3
const int MOTOR_4 = 32;  // IN4

// =====================================
// OTHER OUTPUTS
// =====================================

// L293D #2 - CUTTING MOTOR
const int OUTPUT_G = 19;  // IN3
const int OUTPUT_H = 13;  // IN4

// Drill motor driver outputs
const int DRILL_1 = 25;
const int DRILL_2 = 21;

// Water relay - active LOW
const int WATER_RELAY = 18;

// =====================================
// STOP VEHICLE MOTORS
// =====================================

void stopMotors()
{
  digitalWrite(MOTOR_1, LOW);
  digitalWrite(MOTOR_2, LOW);
  digitalWrite(MOTOR_3, LOW);
  digitalWrite(MOTOR_4, LOW);
}

// =====================================
// SETUP
// =====================================

void setup()
{
  Serial.begin(9600);

  // Initialize vehicle motor pins first
  pinMode(MOTOR_1, OUTPUT);
  pinMode(MOTOR_2, OUTPUT);
  pinMode(MOTOR_3, OUTPUT);
  pinMode(MOTOR_4, OUTPUT);

  stopMotors();

  // Configure other outputs
  pinMode(OUTPUT_G, OUTPUT);
  pinMode(OUTPUT_H, OUTPUT);

  pinMode(DRILL_1, OUTPUT);
  pinMode(DRILL_2, OUTPUT);

  // Relay OFF (active LOW)
  pinMode(WATER_RELAY, OUTPUT);
  digitalWrite(WATER_RELAY, HIGH);

  digitalWrite(OUTPUT_G, LOW);
  digitalWrite(OUTPUT_H, LOW);
  digitalWrite(DRILL_1, LOW);
  digitalWrite(DRILL_2, LOW);

  // Servo PWM configuration
  myservo.setPeriodHertz(50);
  myservo1.setPeriodHertz(50);
  myservo2.setPeriodHertz(50);

  myservo.attach(23, 500, 2400);
  myservo1.attach(22, 500, 2400);
  myservo2.attach(12, 500, 2400);

  // Initial servo positions
  myservo.write(20);
  delay(1000);

  myservo1.write(0);
  myservo2.write(90);

  // Start Bluetooth Classic
  if (!SerialBT.begin("AgriBot"))
  {
    Serial.println("Bluetooth initialization failed!");
    while (true)
    {
      delay(1000);
    }
  }

  Serial.println("AgriBot Bluetooth ready");
  Serial.println("Connect phone to AgriBot");

  SerialBT.println("AgriBot ready");
  SerialBT.println("F=Forward B=Backward");
  SerialBT.println("L=Left R=Right S=Stop");
}

// =====================================
// MAIN LOOP
// =====================================

void loop()
{
  if (SerialBT.available() > 0)
  {
    bt = SerialBT.read();

    // Ignore spaces and line endings
    if (bt == '\r' || bt == '\n' || bt == ' ')
    {
      return;
    }

    bt = toupper((unsigned char)bt);

    Serial.print("Bluetooth command: ");
    Serial.println(bt);

    switch (bt)
    {
      // -----------------------------
      // VEHICLE FORWARD
      // Both sides forward
      // -----------------------------
      case 'F':
        SerialBT.println("Forward");

        digitalWrite(MOTOR_1, HIGH);
        digitalWrite(MOTOR_2, LOW);

        digitalWrite(MOTOR_3, HIGH);
        digitalWrite(MOTOR_4, LOW);
        break;

      // -----------------------------
      // VEHICLE BACKWARD
      // Both sides backward
      // -----------------------------
      case 'B':
        SerialBT.println("Backward");

        digitalWrite(MOTOR_1, LOW);
        digitalWrite(MOTOR_2, HIGH);

        digitalWrite(MOTOR_3, LOW);
        digitalWrite(MOTOR_4, HIGH);
        break;

      // -----------------------------
      // TURN LEFT
      // Left side backward
      // Right side forward
      // -----------------------------
      case 'L':
        SerialBT.println("Left");

        digitalWrite(MOTOR_1, LOW);
        digitalWrite(MOTOR_2, HIGH);

        digitalWrite(MOTOR_3, HIGH);
        digitalWrite(MOTOR_4, LOW);
        break;

      // -----------------------------
      // TURN RIGHT
      // Left side forward
      // Right side backward
      // -----------------------------
      case 'R':
        SerialBT.println("Right");

        digitalWrite(MOTOR_1, HIGH);
        digitalWrite(MOTOR_2, LOW);

        digitalWrite(MOTOR_3, LOW);
        digitalWrite(MOTOR_4, HIGH);
        break;

      // -----------------------------
      // STOP VEHICLE
      // -----------------------------
      case 'S':
        SerialBT.println("Vehicle stop");
        stopMotors();
        break;

      // -----------------------------
      // DRILL MOTOR
      // Runs for 2 seconds
      // -----------------------------
      case 'D':
        SerialBT.println("Drill motor ON");

        digitalWrite(DRILL_1, LOW);
        digitalWrite(DRILL_2, HIGH);

        delay(2000);

        digitalWrite(DRILL_1, LOW);
        digitalWrite(DRILL_2, LOW);

        SerialBT.println("Drill motor OFF");
        break;

      // -----------------------------
      // SEED SERVO
      // -----------------------------
      case 'E':
        SerialBT.println("Seed mechanism");

        myservo1.write(50);
        delay(2000);

        myservo1.write(0);
        delay(1000);
        break;

      // -----------------------------
      // PLOUGH DOWN
      // -----------------------------
      case 'P':
        SerialBT.println("Plough down");
        myservo2.write(140);
        break;

      // -----------------------------
      // PLOUGH UP
      // -----------------------------
      case 'T':
        SerialBT.println("Plough up");
        myservo2.write(90);
        break;

      // -----------------------------
      // DRILL DOWN
      // -----------------------------
      case 'X':
        SerialBT.println("Drill down");
        myservo.write(90);
        break;

      // -----------------------------
      // DRILL UP
      // -----------------------------
      case 'Y':
        SerialBT.println("Drill up");
        myservo.write(20);
        break;

      // -----------------------------
      // CUTTING MOTOR ON
      // L293D #2 - CHANNEL 2
      // -----------------------------
      case 'G':
        SerialBT.println("Cutting motor ON");

        digitalWrite(OUTPUT_G, HIGH);
        digitalWrite(OUTPUT_H, LOW);
        break;

      // -----------------------------
      // CUTTING MOTOR OFF
      // -----------------------------
      case 'H':
        SerialBT.println("Cutting motor OFF");

        digitalWrite(OUTPUT_G, LOW);
        digitalWrite(OUTPUT_H, LOW);
        break;

      // -----------------------------
      // WATER PUMP RELAY
      // Runs for 2 seconds
      // -----------------------------
      case 'W':
        SerialBT.println("Water relay ON");

        digitalWrite(WATER_RELAY, LOW);
        delay(2000);

        digitalWrite(WATER_RELAY, HIGH);

        SerialBT.println("Water relay OFF");
        break;

      // -----------------------------
      // INVALID COMMAND
      // -----------------------------
      default:
        SerialBT.println("Unknown command");
        break;
    }
  }
}
