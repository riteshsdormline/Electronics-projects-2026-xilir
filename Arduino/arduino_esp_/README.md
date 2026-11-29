# arduino_esp_

## Concept

The Arduino Uno reads temperature and humidity from a DHT11 and displays them on an LCD. The online version also uses an ESP-01 to test Wi-Fi connectivity.

## Recovered sketch

`arduino_esp_.ino` is saved as `offline/offline.ino` and `online/online.ino` so each variant opens as an Arduino IDE sketch.

## Platform

- Arduino

## Versions

`offline/` reads and displays the sensor locally without communicating with the ESP-01. `online/` preserves the recovered ESP-01 AT-command Wi-Fi connection test; it does not send sensor data to a cloud service.

## Libraries

- `DHT.h`
- `LiquidCrystal.h`
- `SoftwareSerial.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Network credentials, API tokens, and phone numbers found in the recovered sources have been replaced with placeholders; configure them locally and do not commit private values.

## Notes

Recovered source is preserved as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.