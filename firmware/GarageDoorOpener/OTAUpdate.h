// Over-the-air updates: upload new firmware from the Arduino IDE over Wi-Fi
// (Tools > Port > garage-door at <ip>), protected by OTA_PASSWORD.
#pragma once

#include <ArduinoOTA.h>

inline void otaSetup(const char *hostname, const char *password) {
  ArduinoOTA.setHostname(hostname);
  ArduinoOTA.setPassword(password);
  ArduinoOTA.onStart([]() { Serial.println("[OTA] Update starting"); });
  ArduinoOTA.onEnd([]() { Serial.println("[OTA] Update done, restarting"); });
  ArduinoOTA.onError([](ota_error_t error) { Serial.printf("[OTA] Error %u\n", error); });
  ArduinoOTA.begin();
  Serial.println("[OTA] Ready");
}

inline void otaLoop() { ArduinoOTA.handle(); }
