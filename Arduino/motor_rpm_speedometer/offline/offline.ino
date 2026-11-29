
#include <LiquidCrystal.h>

// LCD pins
// RS, E, D4, D5, D6, D7.
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);\\

const int irPin = 2;

volatile unsigned long pulseCount = 0;

unsigned long lastTime = 0;
unsigned long lastCount = 0;

void countPulse() {
  pulseCount++;
}

void setup() {
  pinMode(irPin, INPUT);

  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("RPM SPEEDOMETER");

  lcd.setCursor(0, 1);
  lcd.print("RPM: 0");

  // IR sensor generates a pulse for each revolution
  attachInterrupt(digitalPinToInterrupt(irPin), countPulse, FALLING);

  lastTime = millis();
}

void loop() {

  if (millis() - lastTime >= 1000) {

    noInterrupts();
    unsigned long currentCount = pulseCount;
    interrupts();

    // Pulses during the last 1 second
    unsigned long pulsesPerSecond = currentCount - lastCount;

    // 1 pulse = 1 revolution
    unsigned long rpm = pulsesPerSecond * 60;

    lcd.setCursor(0, 0);
    lcd.print("RPM: ");
    lcd.print(rpm);
    lcd.print("       ");

    lcd.setCursor(0, 1);
    lcd.print("Count: ");
    lcd.print(currentCount);
    lcd.print("       ");

    lastCount = currentCount;
    lastTime = millis();
  }
}
