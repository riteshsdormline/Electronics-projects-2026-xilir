/*
  FireWatch ESP32-CAM (AI-Thinker) + MQ-2 + MG995 + buzzer + Telegram

  Prototype / educational project. NOT a certified fire alarm or life-safety device.
  Requires Arduino-ESP32 core 3.x, PSRAM enabled, and TensorFlow Lite Micro headers.

  Camera stream:
    Dashboard: http://<ESP32-IP>/
    MJPEG:     http://<ESP32-IP>:81/stream

  Model: model_data.h from the supplied training notebook.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_camera.h>
#include <img_converters.h>
#include <esp_http_server.h>
#include <esp_heap_caps.h>
#include <math.h>
#include <new>

#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model_data.h"

// ===================== USER SETTINGS =====================
const char *WIFI_SSID     = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Create a bot with @BotFather, start a private chat with it, and fill these in.
const char *TELEGRAM_BOT_TOKEN = "PASTE_BOT_TOKEN_HERE";
const char *TELEGRAM_CHAT_ID   = "PASTE_CHAT_ID_HERE";

// Typical MQ-2 comparator modules pull DO LOW when the set threshold is crossed.
// Change to HIGH if your particular board behaves the opposite way.
static constexpr int MQ_TRIGGER_LEVEL = LOW;

static constexpr int MQ2_DO_PIN = 13;  // MQ-2 digital DO through a resistor divider
static constexpr int SERVO_PIN  = 14;  // MG995 signal (external 5-6 V supply; common GND)
static constexpr int BUZZER_PIN = 2;   // drives an NPN transistor; keeps GPIO15 free

static constexpr int SERVO_HOME_DEG = 90;
static constexpr int SERVO_SCAN_DEG = 150; // 60 degrees from home; adjust for your bracket
static constexpr int SERVO_SAFE_MIN = 10;
static constexpr int SERVO_SAFE_MAX = 170;
static constexpr int SERVO_PWM_CHANNEL = 7; // camera XCLK uses LEDC channel 0
static constexpr int SERVO_PWM_HZ = 50;
static constexpr int SERVO_PWM_BITS = 16;
static constexpr int SERVO_MIN_US = 600;
static constexpr int SERVO_MAX_US = 2300;

static constexpr unsigned long SENSOR_CLEAR_MS = 5000;
static constexpr unsigned long RESCAN_INTERVAL_MS = 8000;
static constexpr unsigned long TELEGRAM_RETRY_MS = 30000;
static constexpr unsigned long SERVO_SETTLE_MS = 450;

// Set true only if tests with test_image.py show your camera's RGB channels are reversed.
static constexpr bool SWAP_RB = false;

// AI-Thinker ESP32-CAM camera pins
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

static constexpr int FRAME_W = 320;
static constexpr int FRAME_H = 240;
static constexpr int CROP_X = 40; // centre crop: x=[40,280), y=[0,240)
static constexpr int CROP_SIZE = 240;
static constexpr size_t RGB_BUFFER_BYTES = FRAME_W * FRAME_H * 3;
static constexpr size_t JPEG_COPY_CAP = 128 * 1024;
static constexpr size_t TENSOR_ARENA_BYTES = 300 * 1024;

static uint8_t *rgbBuffer = nullptr;
static uint8_t *jpegCopy = nullptr;
static uint8_t *tensorArena = nullptr;

static tflite::MicroMutableOpResolver<7> opResolver;
static tflite::MicroInterpreter *interpreter = nullptr;
static TfLiteTensor *inputTensor = nullptr;
static TfLiteTensor *outputTensor = nullptr;
static bool modelReady = false;

static httpd_handle_t controlServer = nullptr;
static httpd_handle_t streamServer = nullptr;

static bool mqLatched = false;
static bool scanPending = false;
static bool fireLatched = false;
static bool mqWarningSentThisEpisode = false;
static bool fireMessageSent = false;
static unsigned long sensorClearSince = 0;
static unsigned long lastScanMs = 0;
static unsigned long lastTelegramAttemptMs = 0;
static float confirmedFireScore = 0.0f;
static int confirmedFireAngle = SERVO_HOME_DEG;

// --------------------- Servo PWM ---------------------
static bool initServoPWM() {
  // Arduino-ESP32 core 3.x API; a separate LEDC channel keeps camera XCLK on channel 0.
  return ledcAttachChannel(SERVO_PIN, SERVO_PWM_HZ, SERVO_PWM_BITS, SERVO_PWM_CHANNEL);
}

static void setServoAngle(int angle) {
  angle = constrain(angle, SERVO_SAFE_MIN, SERVO_SAFE_MAX);
  const uint32_t pulseUs = SERVO_MIN_US +
      (uint32_t)(SERVO_MAX_US - SERVO_MIN_US) * (uint32_t)angle / 180U;
  const uint32_t maxDuty = (1UL << SERVO_PWM_BITS) - 1UL;
  const uint32_t duty = (uint64_t)pulseUs * maxDuty / 20000ULL; // 20 ms period at 50 Hz
  ledcWrite(SERVO_PIN, duty);
}

// --------------------- Camera setup ---------------------
static bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM; // Arduino-ESP32 core 3.x field names
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 2;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.grab_mode = CAMERA_GRAB_LATEST;

  if (!psramFound()) {
    Serial.println("ERROR: PSRAM not found. Select an ESP32-CAM board with PSRAM enabled.");
    return false;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("ERROR: esp_camera_init failed: 0x%x\n", err);
    return false;
  }
  return true;
}

// --------------------- Web stream handlers ---------------------
static esp_err_t indexHandler(httpd_req_t *req) {
  const String ip = WiFi.localIP().toString();
  String page;
  page.reserve(750);
  page += "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  page += "<title>FireWatch ESP32-CAM</title></head><body style='font-family:sans-serif'>";
  page += "<h2>FireWatch ESP32-CAM</h2><p>Live camera stream</p>";
  page += "<img style='width:100%;max-width:800px' src='http://" + ip + ":81/stream'>";
  page += "<p>Stream URL: <a href='http://" + ip + ":81/stream'>http://" + ip + ":81/stream</a></p>";
  page += "<p>Prototype only; not a certified fire alarm.</p></body></html>";
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);
}

static esp_err_t streamHandler(httpd_req_t *req) {
  static const char *CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char *BOUNDARY = "\r\n--frame\r\n";
  static const char *PART_HEADER = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

  httpd_resp_set_type(req, CONTENT_TYPE);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  while (true) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Stream: failed to acquire camera frame");
      return ESP_FAIL;
    }

    if (fb->format != PIXFORMAT_JPEG) {
      esp_camera_fb_return(fb);
      return ESP_FAIL;
    }

    char header[80];
    const int headerLen = snprintf(header, sizeof(header), PART_HEADER, (unsigned int)fb->len);
    esp_err_t res = httpd_resp_send_chunk(req, BOUNDARY, strlen(BOUNDARY));
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, header, headerLen);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);

    if (res != ESP_OK) break; // normally means the client disconnected
  }
  httpd_resp_send_chunk(req, nullptr, 0);
  return ESP_OK;
}

static bool startWebServers() {
  httpd_config_t controlConfig = HTTPD_DEFAULT_CONFIG();
  controlConfig.server_port = 80;
  controlConfig.ctrl_port = 32768;
  controlConfig.max_open_sockets = 4;
  controlConfig.lru_purge_enable = true;
  controlConfig.stack_size = 4096;

  if (httpd_start(&controlServer, &controlConfig) != ESP_OK) {
    Serial.println("ERROR: could not start dashboard server on port 80");
    return false;
  }
  httpd_uri_t indexUri = {};
  indexUri.uri = "/";
  indexUri.method = HTTP_GET;
  indexUri.handler = indexHandler;
  httpd_register_uri_handler(controlServer, &indexUri);

  httpd_config_t streamConfig = HTTPD_DEFAULT_CONFIG();
  streamConfig.server_port = 81;
  streamConfig.ctrl_port = 32769;
  streamConfig.max_open_sockets = 2;
  streamConfig.lru_purge_enable = true;
  streamConfig.stack_size = 8192;

  if (httpd_start(&streamServer, &streamConfig) != ESP_OK) {
    Serial.println("ERROR: could not start stream server on port 81");
    return false;
  }
  httpd_uri_t streamUri = {};
  streamUri.uri = "/stream";
  streamUri.method = HTTP_GET;
  streamUri.handler = streamHandler;
  httpd_register_uri_handler(streamServer, &streamUri);
  return true;
}

// --------------------- TensorFlow Lite Micro setup ---------------------
static bool initModel() {
  // The uploaded model's flatbuffer uses exactly these seven builtin op codes:
  // MUL, ADD, CONV_2D, DEPTHWISE_CONV_2D, MEAN, FULLY_CONNECTED, LOGISTIC.
  if (opResolver.AddMul() != kTfLiteOk ||
      opResolver.AddAdd() != kTfLiteOk ||
      opResolver.AddConv2D() != kTfLiteOk ||
      opResolver.AddDepthwiseConv2D() != kTfLiteOk ||
      opResolver.AddMean() != kTfLiteOk ||
      opResolver.AddFullyConnected() != kTfLiteOk ||
      opResolver.AddLogistic() != kTfLiteOk) {
    Serial.println("ERROR: failed to register a TFLite operator");
    return false;
  }

  const tflite::Model *model = tflite::GetModel(fire_model_tflite);
  if (model == nullptr || model->version() != TFLITE_SCHEMA_VERSION) {
    Serial.println("ERROR: model is invalid or its schema version is unsupported");
    return false;
  }

  tensorArena = (uint8_t *)heap_caps_aligned_alloc(
      16, TENSOR_ARENA_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!tensorArena) {
    Serial.println("ERROR: could not allocate TFLite tensor arena in PSRAM");
    return false;
  }

  interpreter = new (std::nothrow) tflite::MicroInterpreter(
      model, opResolver, tensorArena, TENSOR_ARENA_BYTES, nullptr);
  if (!interpreter) {
    Serial.println("ERROR: could not allocate TFLite Micro interpreter");
    return false;
  }
  if (interpreter->AllocateTensors() != kTfLiteOk) {
    Serial.println("ERROR: AllocateTensors failed; try a larger tensor arena if PSRAM allows");
    return false;
  }

  inputTensor = interpreter->input(0);
  outputTensor = interpreter->output(0);
  if (!inputTensor || !outputTensor || inputTensor->type != kTfLiteInt8 || outputTensor->type != kTfLiteInt8) {
    Serial.println("ERROR: this sketch expects an int8 input and int8 output model");
    return false;
  }
  if (inputTensor->dims->size != 4 ||
      inputTensor->dims->data[1] != MODEL_INPUT ||
      inputTensor->dims->data[2] != MODEL_INPUT ||
      inputTensor->dims->data[3] != 3 ||
      outputTensor->bytes < 1 || inputTensor->params.scale <= 0.0f || outputTensor->params.scale <= 0.0f) {
    Serial.println("ERROR: model tensor dimensions/quantization do not match model_data.h settings");
    return false;
  }

  Serial.printf("TFLite model ready: input %dx%dx3, threshold %.2f, model bytes %u\n",
                MODEL_INPUT, MODEL_INPUT, FIRE_THRESHOLD, fire_model_tflite_len);
  return true;
}

// Resize the 240x240 centre crop to MODEL_INPUT using area averaging (similar to Pillow BOX),
// then quantize raw 0..255 RGB pixels using the tensor's actual int8 scale and zero point.
static bool prepareModelInput() {
  if (!rgbBuffer || !inputTensor) return false;
  int8_t *dst = inputTensor->data.int8;
  size_t outIndex = 0;

  for (int oy = 0; oy < MODEL_INPUT; ++oy) {
    const float y0 = (float)oy * CROP_SIZE / MODEL_INPUT;
    const float y1 = (float)(oy + 1) * CROP_SIZE / MODEL_INPUT;
    const int sy0 = (int)floorf(y0);
    const int sy1 = (int)ceilf(y1);

    for (int ox = 0; ox < MODEL_INPUT; ++ox) {
      const float x0 = (float)ox * CROP_SIZE / MODEL_INPUT;
      const float x1 = (float)(ox + 1) * CROP_SIZE / MODEL_INPUT;
      const int sx0 = (int)floorf(x0);
      const int sx1 = (int)ceilf(x1);
      float sums[3] = {0.0f, 0.0f, 0.0f};

      for (int sy = sy0; sy < sy1; ++sy) {
        const float wy = fminf(y1, (float)(sy + 1)) - fmaxf(y0, (float)sy);
        if (wy <= 0.0f) continue;
        for (int sx = sx0; sx < sx1; ++sx) {
          const float wx = fminf(x1, (float)(sx + 1)) - fmaxf(x0, (float)sx);
          if (wx <= 0.0f) continue;
          const size_t inIndex = ((size_t)sy * FRAME_W + (size_t)(CROP_X + sx)) * 3;
          const float weight = wx * wy;
          sums[0] += rgbBuffer[inIndex] * weight;
          sums[1] += rgbBuffer[inIndex + 1] * weight;
          sums[2] += rgbBuffer[inIndex + 2] * weight;
        }
      }

      const float area = (x1 - x0) * (y1 - y0);
      for (int c = 0; c < 3; ++c) {
        int srcC = c;
        if (SWAP_RB && c == 0) srcC = 2;
        else if (SWAP_RB && c == 2) srcC = 0;
        float raw = sums[srcC] / area;
        raw = roundf(constrain(raw, 0.0f, 255.0f));
        float quantized = raw / inputTensor->params.scale + inputTensor->params.zero_point;
        int32_t q = (int32_t)lrintf(quantized);
        if (q < -128) q = -128;
        if (q > 127) q = 127;
        dst[outIndex++] = (int8_t)q;
      }
    }
  }
  return outIndex == inputTensor->bytes;
}

// Copies the JPEG then returns the camera framebuffer immediately, so streaming can keep using buffers.
// Returns NAN on a capture/decode/inference error; otherwise returns model P(fire).
static float classifyCurrentFrame() {
  if (!modelReady || !jpegCopy || !rgbBuffer || !interpreter) return NAN;

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Inference: camera framebuffer unavailable");
    return NAN;
  }

  const bool dimensionsOK = (fb->width == FRAME_W && fb->height == FRAME_H && fb->format == PIXFORMAT_JPEG);
  const size_t jpegLen = fb->len;
  if (!dimensionsOK || jpegLen == 0 || jpegLen > JPEG_COPY_CAP) {
    esp_camera_fb_return(fb);
    Serial.println("Inference: unexpected frame dimensions/format or JPEG too large");
    return NAN;
  }
  memcpy(jpegCopy, fb->buf, jpegLen);
  esp_camera_fb_return(fb);

  if (!fmt2rgb888(jpegCopy, jpegLen, PIXFORMAT_JPEG, rgbBuffer)) {
    Serial.println("Inference: JPEG-to-RGB conversion failed");
    return NAN;
  }
  if (!prepareModelInput()) {
    Serial.println("Inference: input preprocessing failed");
    return NAN;
  }
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Inference: TFLite Invoke failed");
    return NAN;
  }

  const int32_t outputQ = (int32_t)outputTensor->data.int8[0];
  const float probability = (outputQ - outputTensor->params.zero_point) * outputTensor->params.scale;
  return constrain(probability, 0.0f, 1.0f);
}

// --------------------- Telegram notification ---------------------
static String urlEncode(const String &value) {
  const char *hex = "0123456789ABCDEF";
  String out;
  out.reserve(value.length() * 3);
  for (size_t i = 0; i < value.length(); ++i) {
    const uint8_t c = (uint8_t)value[i];
    const bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
    if (safe) out += (char)c;
    else {
      out += '%';
      out += hex[(c >> 4) & 0x0F];
      out += hex[c & 0x0F];
    }
  }
  return out;
}

static bool telegramConfigured() {
  return strlen(TELEGRAM_BOT_TOKEN) > 10 &&
         String(TELEGRAM_BOT_TOKEN) != "PASTE_BOT_TOKEN_HERE" &&
         strlen(TELEGRAM_CHAT_ID) > 1 &&
         String(TELEGRAM_CHAT_ID) != "PASTE_CHAT_ID_HERE";
}

static bool sendTelegramMessage(const String &message) {
  if (WiFi.status() != WL_CONNECTED || !telegramConfigured()) {
    Serial.println("Telegram not sent: Wi-Fi or bot credentials are not configured");
    return false;
  }

  WiFiClientSecure tls;
  tls.setInsecure(); // Prototype convenience only; production deployments should validate Telegram's CA certificate.
  HTTPClient https;
  https.setConnectTimeout(5000);
  https.setTimeout(5000);
  const String url = String("https://api.telegram.org/bot") + TELEGRAM_BOT_TOKEN + "/sendMessage";
  if (!https.begin(tls, url)) {
    Serial.println("Telegram: HTTPS begin failed");
    return false;
  }
  https.addHeader("Content-Type", "application/x-www-form-urlencoded");
  const String body = "chat_id=" + urlEncode(String(TELEGRAM_CHAT_ID)) + "&text=" + urlEncode(message);
  const int code = https.POST(body);
  const String response = (code > 0) ? https.getString() : String("");
  https.end();
  Serial.printf("Telegram HTTP status: %d\n", code);
  if (code >= 200 && code < 300 && response.indexOf("\"ok\":true") >= 0) return true;
  Serial.println("Telegram send failed; will retry where configured");
  return false;
}

static String liveStreamUrl() {
  return String("http://") + WiFi.localIP().toString() + ":81/stream";
}

// --------------------- Alarm/scanning logic ---------------------
static void latchConfirmedFire(float score, int angle) {
  fireLatched = true;
  confirmedFireScore = score;
  confirmedFireAngle = angle;
  fireMessageSent = false;
  lastTelegramAttemptMs = 0;
  setServoAngle(angle); // keep camera looking toward the positive view
  digitalWrite(BUZZER_PIN, HIGH);
  Serial.printf("FIRE CLASSIFICATION: score=%.3f angle=%d deg\n", score, angle);
}

static void runInspectionScan() {
  Serial.println("MQ-2 trigger: starting two-position visual inspection");
  setServoAngle(SERVO_HOME_DEG);
  delay(SERVO_SETTLE_MS);

  float p1 = classifyCurrentFrame();
  Serial.printf("Angle %d: fire score = ", SERVO_HOME_DEG);
  if (isfinite(p1)) Serial.printf("%.3f\n", p1); else Serial.println("capture/model error");

  if (isfinite(p1) && p1 >= FIRE_THRESHOLD) {
    latchConfirmedFire(p1, SERVO_HOME_DEG);
    return;
  }

  const int scanAngle = constrain(SERVO_HOME_DEG + 60, SERVO_SAFE_MIN, SERVO_SAFE_MAX);
  setServoAngle(scanAngle);
  delay(SERVO_SETTLE_MS);

  float p2 = classifyCurrentFrame();
  Serial.printf("Angle %d: fire score = ", scanAngle);
  if (isfinite(p2)) Serial.printf("%.3f\n", p2); else Serial.println("capture/model error");

  if (isfinite(p2) && p2 >= FIRE_THRESHOLD) {
    latchConfirmedFire(p2, scanAngle);
    return;
  }

  // Do not call this an all-clear: MQ-2 can be detecting smoke/flammable gas even without visible flames.
  setServoAngle(SERVO_HOME_DEG);
  if (!mqWarningSentThisEpisode) {
    String msg = "MQ-2 WARNING: smoke/flammable gas threshold triggered, but the camera model did not confirm visible fire in either scan view. This is NOT an all-clear; investigate safely.\nLive stream (same Wi-Fi): " + liveStreamUrl();
    if (sendTelegramMessage(msg)) mqWarningSentThisEpisode = true;
  }
}

static void serviceAlarmState() {
  const bool rawTriggered = (digitalRead(MQ2_DO_PIN) == MQ_TRIGGER_LEVEL);
  const unsigned long now = millis();

  if (rawTriggered) {
    sensorClearSince = 0;
    if (!mqLatched) {
      mqLatched = true;
      scanPending = true;
      mqWarningSentThisEpisode = false;
      lastScanMs = 0;
      Serial.println("MQ-2 digital trigger detected");
    }
  } else if (mqLatched) {
    if (sensorClearSince == 0) sensorClearSince = now;
    if (now - sensorClearSince >= SENSOR_CLEAR_MS) {
      mqLatched = false;
      scanPending = false;
      mqWarningSentThisEpisode = false;
      sensorClearSince = 0;
      Serial.println("MQ-2 has been clear for 5 seconds");
    }
  }

  // Audible warning follows the MQ-2 event and remains latched on visual fire confirmation.
  digitalWrite(BUZZER_PIN, (mqLatched || fireLatched) ? HIGH : LOW);

  if (mqLatched && !fireLatched && (scanPending || now - lastScanMs >= RESCAN_INTERVAL_MS)) {
    scanPending = false;
    lastScanMs = millis();
    runInspectionScan();
  }

  // Retry only until the confirmed-fire Telegram message is delivered.
  if (fireLatched && !fireMessageSent &&
      (lastTelegramAttemptMs == 0 || now - lastTelegramAttemptMs >= TELEGRAM_RETRY_MS)) {
    lastTelegramAttemptMs = now;
    String msg = "FIRE DETECTED by ESP32-CAM vision model. Score: " + String(confirmedFireScore, 3) +
                 " (threshold " + String(FIRE_THRESHOLD, 2) + "). Camera angle: " +
                 String(confirmedFireAngle) + " degrees. MQ-2 was triggered.\nLive stream (same Wi-Fi): " +
                 liveStreamUrl() +
                 "\nPlease verify immediately. This DIY prototype is not a certified fire alarm.";
    fireMessageSent = sendTelegramMessage(msg);
  }
}

// --------------------- Arduino entry points ---------------------
void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(MQ2_DO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println();
  Serial.println("FireWatch ESP32-CAM booting...");

  if (!initCamera()) {
    Serial.println("Camera initialization failed. Restart after checking power, ribbon cable, board selection and PSRAM.");
    while (true) delay(1000);
  }

  rgbBuffer = (uint8_t *)heap_caps_malloc(RGB_BUFFER_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  jpegCopy = (uint8_t *)heap_caps_malloc(JPEG_COPY_CAP, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!rgbBuffer || !jpegCopy) {
    Serial.println("WARNING: image-processing buffers could not be allocated; stream will still run, inference disabled");
  }

  if (!initServoPWM()) {
    Serial.println("WARNING: servo PWM initialization failed; check Arduino-ESP32 core 3.x and GPIO14 wiring");
  } else {
    setServoAngle(SERVO_HOME_DEG);
    delay(500);
  }

  modelReady = (rgbBuffer && jpegCopy && initModel());
  if (!modelReady) Serial.println("WARNING: vision model is unavailable; MQ-2 buzzer and stream will still operate");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  const unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 30000) {
    delay(400);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi IP: ");
    Serial.println(WiFi.localIP());
    if (startWebServers()) {
      Serial.print("Dashboard: http://"); Serial.print(WiFi.localIP()); Serial.println("/");
      Serial.print("MJPEG stream: "); Serial.println(liveStreamUrl());
    }
  } else {
    Serial.println("WARNING: Wi-Fi connection failed. MQ-2 buzzer still works locally; stream/Telegram need Wi-Fi.");
  }

  Serial.println("Ready. The MQ-2 module must be warmed up and its potentiometer calibrated.");
}

void loop() {
  serviceAlarmState();
  delay(10); // yield; the HTTP stream handlers run in their own server task(s)
}
