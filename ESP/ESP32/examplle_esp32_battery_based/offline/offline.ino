
#include <DHT.h>
#include <LiquidCrystal.h>

// -------- DHT11 --------
#define DHT_PIN 4
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

// -------- HC-SR04 --------
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

// -------- 16x2 Parallel LCD --------
// LiquidCrystal(RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(13, 14, 16, 17, 19, 23);

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  dht.begin();

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ESP32 Sensor");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(2000);
  lcd.clear();
}

float readDistanceCM() {
  // Send a 10-microsecond trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Timeout after 30 ms
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);

  if (duration == 0) {
    return -1.0;
  }

  // Speed of sound conversion to centimeters
  return duration * 0.0343f / 2.0f;
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  float distance = readDistanceCM();

  // -------- LCD display --------
  lcd.setCursor(0, 0);

  if (isnan(temperature) || isnan(humidity)) {
    lcd.print("DHT11 read error");
    lcd.setCursor(0, 1);
    lcd.print("Check wiring   ");
  } else {
    // Example: T:25.4C H:60%
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C H:");
    lcd.print(humidity, 0);
    lcd.print("%   ");
  }

  lcd.setCursor(0, 1);

  if (distance < 0) {
    lcd.print("Dist: No echo   ");
  } else if (distance > 400.0) {
    lcd.print("Dist: >400 cm   ");
  } else {
    lcd.print("Dist:");
    lcd.print(distance, 1);
    lcd.print(" cm      ");
  }

  // -------- Serial Monitor --------
  Serial.println("--------------------");

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11: Read error");
  } else {
    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity, 0);
    Serial.println(" %");
  }

  if (distance < 0) {
    Serial.println("Distance: No echo");
  } else {
    Serial.print("Distance: ");
    Serial.print(distance, 1);
    Serial.println(" cm");
  }

  delay(2000);
}
