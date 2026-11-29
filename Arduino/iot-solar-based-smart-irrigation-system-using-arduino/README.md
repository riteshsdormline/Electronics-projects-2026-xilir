# iot-solar-based-smart-irrigation-system-using-arduino

## Concept

include the library code:

## Recovered sketch

`iot-solar-based-smart-irrigation-system-using-arduino.ino` is saved as `offline/offline.ino` and `online/online.ino` so each variant opens as an Arduino IDE sketch.

## Platform

- Arduino

## Versions

`online/` preserves the recovered network-enabled behavior. `offline/` avoids network calls while retaining local sensor readings and hardware controls where the original project supports them.

## Libraries

- `dht.h`
- `LiquidCrystal.h`
- `SoftwareSerial.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Network credentials, API tokens, and phone numbers found in the recovered sources have been replaced with placeholders; configure them locally and do not commit private values.

## Notes

Recovered source is preserved as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.