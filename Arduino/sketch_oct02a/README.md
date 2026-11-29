# sketch_oct02a

## Concept

An HX711 pressure monitor displays readings on an LCD and activates local alert outputs when pressure falls below the configured threshold. The online version sends an SMS through a connected GSM module.

## Sketch files

`sketch_oct02a.ino` is saved as `offline/offline.ino` so it opens as an Arduino IDE sketch.

## Platform

- Arduino

## Versions

`online/` provides GSM/SMS alerts; configure `YOUR_PHONE_NUMBER` in a local copy before testing. `offline/` keeps the LCD and local alert outputs without sending SMS.

## Libraries

- `LiquidCrystal.h`
- `Q2HX711.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Configure any required credentials or phone numbers in a local copy; do not commit private values.

## Notes

Use the included sketches as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.