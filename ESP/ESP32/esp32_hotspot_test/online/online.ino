
#include <WiFi.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

void setup() {
  Serial.begin(115200);
  delay(1500);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  Serial.println("\nScanning for Wi-Fi networks...");
  int count = WiFi.scanNetworks();

  bool found = false;

  for (int i = 0; i < count; i++) {
    Serial.printf("%s | RSSI: %d dBm | Channel: %d\n",
                  WiFi.SSID(i).c_str(),
                  WiFi.RSSI(i),
                  WiFi.channel(i));

    if (WiFi.SSID(i) == WIFI_SSID) {
      found = true;
    }
  }

  WiFi.scanDelete();

  if (!found) {
    Serial.println("ERROR: Hotspot 'project' not found.");
    Serial.println("Check hotspot name, 2.4 GHz band and range.");
    return;
  }

  Serial.println("\nHotspot found. Connecting...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    Serial.printf("WiFi status: %d\n", WiFi.status());
    delay(1000);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nCONNECTED!");
    Serial.print("ESP32 IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength: ");
    Serial.println(WiFi.RSSI());
  } else {
    Serial.println("\nCONNECTION FAILED");
    Serial.printf("Final WiFi status: %d\n", WiFi.status());
  }
}

void loop() {
  delay(1000);
}
