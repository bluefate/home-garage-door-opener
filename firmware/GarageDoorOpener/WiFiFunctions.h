#pragma once

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include "LEDControl.h"


inline void setupWiFi(const char* ssid, const char* password) {
  Serial.println("[WiFi] Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
    toggleLED(RED);
  }
  Serial.print("\n");

  Serial.println("[WiFi] WiFi connected!");
  Serial.println("[WiFi] IP Address: " + WiFi.localIP().toString());
}
