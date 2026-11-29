# iot-solar-based-smart-irrigation-system-using-arduino

## Concept

include the library code:

## Sketch files

`iot-solar-based-smart-irrigation-system-using-arduino.ino` is saved as `offline/offline.ino` and `online/online.ino` so each variant opens as an Arduino IDE sketch.

## Platform

- Arduino

## Versions

`online/` provides network connectivity. `offline/` avoids network calls while retaining local sensor readings and hardware controls where supported.

## Libraries

- `dht.h`
- `LiquidCrystal.h`
- `SoftwareSerial.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Configure any required credentials or phone numbers in a local copy; do not commit private values.

## Notes

Use the included sketches as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.