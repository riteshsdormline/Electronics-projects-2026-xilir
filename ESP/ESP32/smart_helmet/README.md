# smart_helmet

## Concept

ESP32 BIKE SAFETY SYSTEM FINAL MPU6050 + GPS + GSM + LCD + BUZZER + MANUAL SOS

## Sketch files

`smart_helmet.ino` is saved as `offline/offline.ino` so it opens as an Arduino IDE sketch.

## Platform

- ESP32

## Versions

`online/` provides GSM/SMS alerts; configure `YOUR_PHONE_NUMBER` in a local copy before testing. `offline/` keeps the local GPS, sensor, display, and alarm behavior without sending SMS.

## Libraries

- `Adafruit_MPU6050.h`
- `Adafruit_Sensor.h`
- `LiquidCrystal.h`
- `TinyGPS++.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Configure any required credentials or phone numbers in a local copy; do not commit private values.

## Notes

Use the included sketches as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.