# sketch_oct02a

## Concept

An HX711 pressure monitor displays readings on an LCD and activates local alert outputs when pressure falls below the configured threshold. The online version sends an SMS through a connected GSM module.

## Recovered sketch

`sketch_oct02a.ino` is saved as `offline/offline.ino` so it opens as an Arduino IDE sketch.

## Platform

- Arduino

## Versions

`online/` preserves the recovered GSM/SMS alert behavior; replace `YOUR_PHONE_NUMBER` with a number in your local copy before testing. `offline/` keeps the LCD and local alert outputs without sending SMS.

## Libraries

- `LiquidCrystal.h`
- `Q2HX711.h`

## Setup

1. Open the desired `.ino` file in Arduino IDE or PlatformIO.
2. Select the matching board and install the listed libraries.
3. Check the sketch comments for wiring and pin assignments before connecting hardware.
4. Network credentials, API tokens, and phone numbers found in the recovered sources have been replaced with placeholders; configure them locally and do not commit private values.

## Notes

Recovered source is preserved as the project reference. Confirm voltage levels, power requirements, and actuator safety before testing.