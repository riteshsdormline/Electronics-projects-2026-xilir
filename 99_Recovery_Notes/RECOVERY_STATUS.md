# Project Code Recovery Archive

Recovery window requested: 2026-09-21 through 2026-11-27.

## Files included (original saved source, credential-redacted copies)

### Solar monitoring
- Six saved source variants from 2026-11-13, 2026-11-19 and 2026-11-20 are preserved separately.
- `Solar_IoT_SRAM_optimized_2026-11-20_063710_latest_recovered.txt` is the latest timestamped full source recovered from the Library. It uses the 10k+10k divider ratio of 2.00 in the source.
- `solar_monitor_thingspeak_fixed_2026-11-19_saved_sketch.ino` is a separately saved generated sketch; it uses different calibration/API settings and is not silently merged with the Nov 20 version.
- The offline/no-IoT solar sketch was referenced in chat history but was not found as a complete saved source file in the available Library search.

### Bike safety
- Full source saved 2026-10-13: ESP32 bike safety system with MPU6050, GPS, GSM, LCD, buzzer and manual SOS.

### FireWatch
- Full ESP32-CAM source, model_data.h and README from the saved 2026-10-11 FireWatch project package.
- This is a vision prototype, not a certified fire alarm.

### Diagnostics
- ESP-01 serial AT bridge is a reconstructed utility sketch, not claimed as verbatim original.

## Historical projects identified but complete source not recovered as a saved file

- Sep 21: Uno ultrasonic button/buzzer, five HC-SR04 + five ISD1820, other distance alarm variant.
- Oct 24: ESP32 DHT11 + HC-SR04 + 16x2 LCD.
- Nov 3: Uno HC-05 Bluetooth car and universal ESP32 Bluetooth/Wi-Fi agricultural robot.
- Nov 11: Uno BMS with ACS712, DHT11, ESP-01, relay and ThingSpeak.
- Air-quality monitor (MQ5/MQ7/MQ135/DHT11/ESP-01).
- EV road charging IR/relay controller (8-channel and revised 4-channel).
- Automatic power supply controller (20x4 LCD, four voltage sources, four relays).
- Fog detector, bathroom PIR occupancy system, transformer health monitoring.
- Smart field monitoring ESP32 + ThingSpeak.
- STM32F401RCT6 universal expansion controller (MCP23017 / 74HC165 / 74HC595).

For these projects, the available conversation summaries preserve wiring, requirements and some snippets, but not the complete final source text. No reconstructed code is labelled as original.

## Credential handling

Wi-Fi passwords, ThingSpeak write keys, Telegram bot tokens and chat IDs are replaced with placeholders in this archive. Fill in your own credentials before uploading.
