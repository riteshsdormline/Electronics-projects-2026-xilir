#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// =====================================
// L298N MOTOR DRIVER PINS
// =====================================
#define ENA 3
#define IN1 4
#define IN2 5

#define IN3 6
#define IN4 7
#define ENB 10

// =====================================
// BLE UUIDs
// =====================================
#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLECharacteristic *pCharacteristic;

// =====================================
// MOTOR FUNCTIONS
// =====================================

void forward() {

  analogWrite(ENA, 200);
  analogWrite(ENB, 200);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward() {

  analogWrite(ENA, 200);
  analogWrite(ENB, 200);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void left() {

  analogWrite(ENA, 200);
  analogWrite(ENB, 200);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void right() {

  analogWrite(ENA, 200);
  analogWrite(ENB, 200);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopCar() {

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// =====================================
// BLE CALLBACK
// =====================================

class MyCallbacks : public BLECharacteristicCallbacks {

  void onWrite(BLECharacteristic *pCharacteristic) {

    String command = pCharacteristic->getValue();

    if (command.length() > 0) {

      char c = command[0];

      Serial.print("Command: ");
      Serial.println(c);

      if (c == 'F' || c == 'f') {
        forward();
      }

      else if (c == 'B' || c == 'b') {
        backward();
      }

      else if (c == 'L' || c == 'l') {
        left();
      }

      else if (c == 'R' || c == 'r') {
        right();
      }

      else if (c == 'S' || c == 's') {
        stopCar();
      }
    }
  }
};

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Motor pins
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopCar();

  // Start BLE
  BLEDevice::init("ESP32_C3_CAR");

  BLEServer *pServer = BLEDevice::createServer();

  BLEService *pService =
    pServer->createService(SERVICE_UUID);

  pCharacteristic =
    pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_NOTIFY
    );

  pCharacteristic->addDescriptor(
    new BLE2902()
  );

  pCharacteristic->setCallbacks(
    new MyCallbacks()
  );

  pCharacteristic->setValue("ESP32 C3 Car Ready");

  pService->start();

  BLEAdvertising *pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);

  BLEDevice::startAdvertising();

  Serial.println("================================");
  Serial.println("ESP32-C3 Bluetooth Car Ready");
  Serial.println("BLE Name: ESP32_C3_CAR");
  Serial.println("================================");
}

// =====================================
// LOOP
// =====================================

void loop() {

  // BLE handles commands automatically
  delay(10);
}
