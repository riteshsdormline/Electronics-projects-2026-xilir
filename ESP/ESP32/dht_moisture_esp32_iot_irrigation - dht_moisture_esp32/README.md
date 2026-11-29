# dht_moisture_esp32_iot_irrigation - dht_moisture_esp32

## Concept

A ESP32 project focused on dht moisture esp32 iot irrigation   dht moisture esp32.

## Sketch files

`dht_moisture_esp32.ino` is saved as `offline/offline.ino` and `online/online.ino` so each variant opens as an Arduino IDE sketch.

## Platform

- ESP32

## Versions

`online/` provides network connectivity. `offline/` avoids network calls while retaining local sensor readings and hardware controls where supported.

## Libraries

- `DHT.h`
- `hd44780.h`
- `hd44780ioClass/hd44780_I2Cexp.h`
- `WiFiClientSecure.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Configure any required credentials or phone numbers in a local copy; do not commit private values.

## Notes

Use the included sketches as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.