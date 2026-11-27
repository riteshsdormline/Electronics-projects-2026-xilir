# FireWatch ESP32-CAM — model-based scanning and Telegram alert prototype

This project combines an AI-Thinker ESP32-CAM, OV2640 camera, MQ-2 module, MG995 servo, buzzer, a TensorFlow Lite Micro model, and Telegram messaging. The supplied `model_data.h` is included unchanged.

> **Safety:** This is a DIY experiment, not a certified smoke detector or life-safety device. The MQ-2 responds to multiple gases (including alcohol/LPG/hydrogen) and can false-trigger; the image model can miss obscured, distant, small, or poorly lit flames. Keep a certified smoke/fire alarm installed. Never use software classification as permission to ignore an MQ-2 alarm.

## Behaviour

1. The camera streams JPEG/MJPEG continuously at QVGA (320×240); the dashboard is served on port 80 and the stream on port 81.
2. If the MQ-2 module's digital `DO` signal reaches its configured alarm level, the buzzer activates and the camera inspects the home angle (90°).
3. It copies a camera JPEG and releases the camera framebuffer before expensive inference, to reduce contention with the stream task.
4. It reproduces the model notebook's centre crop and area-average downsampling to 64×64, then quantizes RGB using the model input tensor's scale/zero point.
5. If the score reaches `FIRE_THRESHOLD` (0.60 in the supplied header), the servo holds the positive view, the buzzer remains on, and Telegram sends a fire alert. If not, it rotates to 150° (60° from home) and checks again.
6. If neither image confirms fire, the servo returns home and Telegram sends a warning that the MQ-2 triggered but the vision model did not confirm visible fire. This is deliberately **not** described as an all-clear. It re-scans while the MQ-2 remains triggered. A confirmed visual-fire alert stays latched until restart.

## Wiring (AI-Thinker ESP32-CAM)

| Part | Connection | Important note |
|---|---|---|
| MQ-2 VCC | 5 V supply | Sensor heater draws significant current; allow for it in the power supply. |
| MQ-2 GND | Common GND | Common ground with ESP32-CAM and servo supply. |
| MQ-2 DO | Through divider to GPIO13 | Do **not** connect a 5 V logic signal directly to ESP32 GPIO. Suggested divider: DO → 10 kΩ → GPIO13; GPIO13 → 20 kΩ → GND (about 3.3 V when DO is 5 V). Check your specific module with a meter. |
| MG995 signal (orange/yellow) | GPIO14 | PWM generated on LEDC channel 7; camera XCLK uses channel 0. |
| MG995 V+ (red) | Separate regulated 5–6 V supply | Use a supply with roughly 2 A peak-current margin for this servo, depending on mechanical load. **Do not power MG995 from 3.3 V or the ESP32-CAM regulator.** |
| MG995 GND (brown/black) | Common GND | Tie the external servo supply ground to ESP32-CAM GND. Do not feed external 5 V into the ESP32 3.3 V pin. |
| Buzzer + | External 3–5 V matching buzzer rating | Use an active buzzer for simple ON/OFF operation. |
| Buzzer − | NPN transistor collector | Drive with an NPN (e.g., 2N2222/BC547); emitter to GND, GPIO2 through ~1 kΩ to base, and ~10 kΩ base-to-GND. Add a flyback diode if it is an electromagnetic buzzer. Keep GPIO2 low/floating at reset for reliable bootloading. |

**Grounds:** ESP32-CAM GND, MQ-2 GND, transistor/buzzer GND, and external servo-supply negative must be common. Use separate regulated power for the MG995; servo stalls can reset the ESP32 and break Wi-Fi/camera streaming.

This pin assignment assumes you are not using the microSD slot. Avoid using GPIO12 for the servo or any signal that can pull it high at reset; it is a flash-voltage strapping pin. GPIO13/14 are used for the MQ-2 and servo here, respectively, and the board's SD card cannot be used at the same time.

## Arduino IDE setup

1. Install a recent **Arduino-ESP32 core 3.x** and select **AI Thinker ESP32-CAM**. Enable PSRAM in the board menu.
2. Add the TensorFlow Lite Micro Arduino library. The common TensorFlow-maintained Arduino example library is installed by cloning the repository into `~/Arduino/libraries/Arduino_TensorFlowLite`:

   ```bash
   mkdir -p ~/Arduino/libraries
   cd ~/Arduino/libraries
   git clone https://github.com/tensorflow/tflite-micro-arduino-examples Arduino_TensorFlowLite
   ```

   This repository is archived upstream, so library/core compatibility may vary. If it fails against your Arduino-ESP32 core, the maintained Espressif `esp-tflite-micro` component is an alternative, but it uses ESP-IDF rather than this Arduino sketch.
3. Open `FireWatch_ESP32CAM.ino`. Keep `model_data.h` in the same sketch folder.
4. Fill in `WIFI_SSID`, `WIFI_PASSWORD`, `TELEGRAM_BOT_TOKEN`, and `TELEGRAM_CHAT_ID`.
5. Upload with a USB-to-serial adapter: GPIO0 to GND only while uploading, then disconnect GPIO0 from GND and reset. Use 115200 baud in Serial Monitor.
6. When connected, open `http://<IP printed in Serial Monitor>/` on a device on the same Wi-Fi. Direct stream: `http://<IP>:81/stream`.

The sketch uses Arduino-ESP32 core 3.x APIs (including the `pin_sccb_sda` camera configuration field and `ledcAttachChannel`). With an older core, these names/APIs differ.

## Telegram setup

1. In Telegram, open **@BotFather**, create a bot using `/newbot`, and copy its token.
2. Open your new bot and press **Start** / send `/start` from the account that should receive alerts.
3. Obtain your private chat ID from the bot API's `getUpdates` response, then enter the ID and token in the sketch. Treat the token like a password and don't publish it.
4. The sketch calls Telegram's HTTPS `sendMessage` endpoint. For prototype convenience it skips certificate validation (`setInsecure()`); **do not use that TLS setting in a production/safety system**. Use proper CA validation for a real deployment.

The Telegram message includes the stream URL with the ESP32's LAN IP. That URL is normally reachable only while your phone is on the same home network. For off-site viewing, use a VPN such as a private mesh VPN; do not expose the raw camera web server directly to the public Internet with port forwarding.

## Test sequence

1. **Camera only:** Upload and confirm the dashboard and MJPEG stream work before connecting the sensor/servo.
2. **Servo only:** Confirm home angle 90° and scan angle 150° do not hit mechanical stops. Adjust `SERVO_HOME_DEG`, `SERVO_SCAN_DEG`, and the pulse limits to your bracket; do not force the MG995 against a hard stop.
3. **MQ-2 only:** Warm up the module and calibrate the onboard potentiometer. Confirm the digital output changes as expected. If the logic is inverted, switch `MQ_TRIGGER_LEVEL` from `LOW` to `HIGH`. Never connect a 5 V DO directly to the ESP32 pin.
4. **Model sanity check:** Use the notebook's `test_image.py` against known indoor no-fire photos and representative flames, then compare predictions from the real OV2640 camera. Camera lighting, focus, viewing distance, color order, and compression may change results.
5. **Full system:** Test with safe pre-recorded images/videos and non-hazardous sensor stimuli. Do not use an uncontrolled open flame to test electronics. Verify sensor-only warnings, a confirmed-image alert, scan retry, local buzzer, and the live stream during a scan.

## Notes and limitations

- The header sets `MODEL_INPUT` to 64 and `FIRE_THRESHOLD` to 0.60. The code reads the model's input/output quantization parameters instead of hardcoding them.
- The notebook's image test path is 320×240 → centre-crop 240×240 → area-average to 64×64. The code approximates the Pillow BOX resampling with weighted area averaging.
- The model is a whole-image `no_fire`/`fire` classifier, not an object detector; it does not return a flame bounding box or location.
- I could inspect the supplied header and notebook, but this environment does not have the Arduino toolchain installed, so the `.ino` has not been compiled or hardware-tested here. Library/API version mismatches may require adjustment.
- In the supplied notebook, `OWN_DIR` is set to a single `.jpeg` file, but the `--own` option expects a directory containing `fire/` and `no_fire/` subfolders. As written, that personal image won't be imported into training unless the path is changed to the directory with those two folders.
