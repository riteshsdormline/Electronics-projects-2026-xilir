# IOT_transformer_monitoring_system_8423488982

## Concept

Preserve your existing pin order. Adjust after checking your actual modules.

## Sketch files

`IOT_transformer_monitoring_system_8423488982.ino` is saved as `offline/offline.ino` and `online/online.ino` so each variant opens as an Arduino IDE sketch.

## Platform

- ESP32

## Versions

`online/` provides network connectivity. `offline/` avoids network calls while retaining local sensor readings and hardware controls where supported.

## Libraries

- `DHT.h`
- `LiquidCrystal.h`
- `WiFiClientSecure.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Configure any required credentials or phone numbers in a local copy; do not commit private values.

## Notes

Use the included sketches as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.