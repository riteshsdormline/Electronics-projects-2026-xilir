# XiLiR Electronics Projects

This repository contains 68 Arduino and ESP32 projects, organized by hardware platform. Each project folder includes a short concept and setup guide.

## Layout

- `Arduino/` contains Uno/AVR sketches, including projects that use an ESP8266 as a serial Wi-Fi modem.
- `ESP/ESP32/` contains sketches designed for ESP32 boards.
- `offline/` and `online/` contain separate variants when a project supports both. Local-only projects are offline-only; the Wi-Fi connectivity diagnostic is online-only.

Credentials and phone numbers are represented by safe placeholders. Do not commit credentials or personal contact details. Hardware/library requirements and variant limitations are documented in each project README.

Offline variants retain local sensor, display, and actuator behavior while disabling network actions where feasible. Online variants provide connectivity where supported. Projects without an existing online feature do not add one.

Similar or alternate project versions are listed separately to preserve their distinct functionality.