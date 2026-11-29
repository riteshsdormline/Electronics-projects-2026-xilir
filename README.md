# Recovered XiLiR Electronics Projects

This repository contains 68 sketches recovered from `Ritesh_Folder.zip` and `XiLiR Project Codes.zip`. Projects are grouped by hardware platform, with a short concept and setup README in each project folder.

## Layout

- `Arduino/` contains Uno/AVR sketches, including projects that use an ESP8266 as a serial Wi-Fi modem.
- `ESP/ESP32/` contains sketches designed for ESP32 boards.
- `offline/` and `online/` hold separate variants where the recovered project supports both. Local-only projects are kept offline-only; the Wi-Fi connectivity diagnostic is online-only.

Real credential and phone-number literals found in the recovered sources were replaced with safe placeholders before publishing. Do not commit credentials or personal contact details. Hardware/library requirements and variant limitations are documented in each project README.

Offline variants preserve local sensor, display, and actuator behavior while disabling network actions where feasible. Online variants retain the recovered connectivity behavior. Projects that had no meaningful online feature were not given an invented cloud implementation.

Some projects are multiple recovered versions or similarly named experiments; they are retained separately rather than merged.