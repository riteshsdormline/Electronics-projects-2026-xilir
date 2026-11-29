#include <Q2HX711.h>
#include <LiquidCrystal.h>

// LCD pins (RS, EN, D4, D5, D6, D7)
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// HX711 pins
const byte hx711_data_pin = A4;
const byte hx711_clock_pin = A5;

// Output alert pins
const int ALERT_PIN1 = 3;
const int ALERT_PIN2 = 4;

// GSM variables
int timesToSend = 1;
int count = 0;

// Pressure threshold
const long PRESSURE_LIMIT = 95000;

Q2HX711 hx711(hx711_data_pin, hx711_clock_pin);

void setup() {
  Serial.begin(9600);  // for GSM and debugging

  pinMode(ALERT_PIN1, OUTPUT);
  pinMode(ALERT_PIN2, OUTPUT);
  digitalWrite(ALERT_PIN1, LOW);
  digitalWrite(ALERT_PIN2, LOW);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Pressure GSM");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();
  lcd.print("P:");
}

void loop() {
  long rawValue = hx711.read();
  float pressure = rawValue / 100.0;  // adjust calibration if needed

  // Print to Serial
  Serial.print("Pressure: ");
  Serial.println(pressure, 0);

  // Display on LCD
  lcd.setCursor(0, 0);
  lcd.print("P: ");
  lcd.print(pressure, 0);
  lcd.print("    ");

  // If pressure is LOW
  if (pressure < PRESSURE_LIMIT) {
    lcd.setCursor(0, 1);
    lcd.print("LOW PRESSURE!");
    digitalWrite(ALERT_PIN1, HIGH);
    digitalWrite(ALERT_PIN2, HIGH);

    // --- GSM alert ---
    count = 0;
    Serial.println("AT+CMGF=1");  // Set GSM to text mode
    delay(1000);

    while (count < timesToSend) {
      delay(1500);
      Serial.print("AT+CMGS=\"");
      Serial.print("YOUR_PHONE_NUMBER");// replace with your phone number
      Serial.println("\"");
      delay(500);

      // Message body includes pressure reading
      Serial.print("ALERT: Pressure Low! Current = ");
      Serial.print(pressure, 0);
      Serial.println(" units");

      delay(500);
      Serial.write(26);  // CTRL+Z to send
      delay(1000);

      lcd.setCursor(0, 1);
      lcd.print("Alert Sent      ");
      delay(8000);
      lcd.setCursor(0, 1);
      lcd.print("                ");

      count++;
    }
    // Keeps D3/D4 HIGH until reset
  }
  else {
    lcd.setCursor(0, 1);
    lcd.print("NORMAL         ");
    digitalWrite(ALERT_PIN1, LOW);
    digitalWrite(ALERT_PIN2, LOW);
  }

  delay(1000);
}
