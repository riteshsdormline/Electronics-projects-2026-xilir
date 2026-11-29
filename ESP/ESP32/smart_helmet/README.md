# smart_helmet

## Concept

ESP32 BIKE SAFETY SYSTEM FINAL MPU6050 + GPS + GSM + LCD + BUZZER + MANUAL SOS

## Recovered sketch

`smart_helmet.ino` is saved as `offline/offline.ino` so it opens as an Arduino IDE sketch.

## Platform

- ESP32

## Versions

`online/` preserves the recovered GSM/SMS alert behavior; replace `YOUR_PHONE_NUMBER` with a number in your local copy before testing. `offline/` keeps the local GPS, sensor, display, and alarm behavior without sending SMS.

## Libraries

- `Adafruit_MPU6050.h`
- `Adafruit_Sensor.h`
- `LiquidCrystal.h`
- `TinyGPS++.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Network credentials, API tokens, and phone numbers found in the recovered sources have been replaced with placeholders; configure them locally and do not commit private values.

## Notes

Recovered source is preserved as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.