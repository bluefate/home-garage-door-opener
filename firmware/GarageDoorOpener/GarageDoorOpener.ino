#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>

const char* ssid = "your-wifi-name";
const char* password = "your-wifi-password";

void setup() {
  Serial.begin(115200);
  Serial.println("\n[OTA Example]");

  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("[WiFi] Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[WiFi] Connected!");
  Serial.print("[WiFi] IP Address: ");
  Serial.println(WiFi.localIP());

  // Optional: Hostname & Password
  ArduinoOTA.setHostname("ESP8266_OTA_Test");
  ArduinoOTA.setPassword("your-ota-password");

  // OTA Callbacks (optional, but useful)
  ArduinoOTA.onStart([]() {
    Serial.println("[OTA] Start updating...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\n[OTA] Update finished!");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("[OTA] Progress: %u%%\r", (progress * 100) / total);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("[OTA] Error[%u]\n", error);
  });

  // Initialize OTA
  ArduinoOTA.begin();
  Serial.println("[OTA] Ready for updates.");
}

void loop() {
  // Listen for OTA requests
  ArduinoOTA.handle();
}
