// Garage door opener: a NodeMCU (ESP8266) with a relay wired across the
// opener's wall-button terminals. A small HTTP API on the local network
// "presses" that button, so any phone or computer app that can send an
// HTTP request can open or close the door.
//
// API (port 8043):
//   GET /light/on      press the button: close the relay contact for 2 s
//   GET /light/off     release the button (open the relay contact)
//   GET /light/status  report whether the relay contact is closed
//   GET /light/reset   restart the board
//
// The "light" names and the "lightOn" JSON field are kept as they were so
// existing phone shortcuts keep working; "lightOn" means "relay contact closed".
//
// New firmware can also be uploaded over Wi-Fi (OTA) from the Arduino IDE,
// protected by OTA_PASSWORD from secrets.h.

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in
#include "OTAUpdate.h"

#ifndef OTA_PASSWORD
#error "Add OTA_PASSWORD to secrets.h (see secrets.example.h)"
#endif

// ---------- Settings ----------
const char *HOSTNAME = "garage-door";      // also reachable as http://garage-door.local:8043
const uint16_t HTTP_PORT = 8043;
const uint8_t RELAY_PIN = 13;              // D7 (GPIO13) on a NodeMCU
const unsigned long PRESS_MS = 2000;       // how long the "button" is held
const unsigned long WIFI_RETRY_MS = 2000;  // wait between connection checks
const int WIFI_MAX_RETRIES = 15;           // restart after about 30 s without Wi-Fi

ESP8266WebServer server(HTTP_PORT);
bool relayClosed = false;

// ---------- Relay ----------
void setRelay(bool closed) {
  relayClosed = closed;
  digitalWrite(RELAY_PIN, closed ? HIGH : LOW);
  digitalWrite(LED_BUILTIN, closed ? LOW : HIGH);  // built-in LED is active-low: on while pressed
}

String statusJson() {
  return String("{\"lightOn\":") + (relayClosed ? "true" : "false") + "}";
}

// ---------- HTTP handlers ----------
void handlePress() {
  Serial.println("Button pressed");
  setRelay(true);
  server.send(200, "application/json", statusJson());
  delay(PRESS_MS);
  setRelay(false);
  Serial.println("Button released");
}

void handleRelease() {
  Serial.println("Button released");
  setRelay(false);
  server.send(200, "application/json", statusJson());
}

void handleStatus() {
  String body = statusJson();
  Serial.println("Status: " + body);
  server.send(200, "application/json", body);
}

void handleRestart() {
  Serial.println("Restarting");
  server.send(200, "application/json", "{\"restarting\":true}");
  delay(100);  // let the reply go out before restarting
  ESP.restart();
}

void handleNotFound() {
  String message = "Not found\n\nURI: " + server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\n";
  server.send(404, "text/plain", message);
}

// ---------- Wi-Fi ----------
void connectWiFi() {
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.hostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(WIFI_RETRY_MS);
    Serial.print(".");
    if (++retries > WIFI_MAX_RETRIES) {
      Serial.println("\nNo Wi-Fi, restarting");
      ESP.restart();
    }
  }

  Serial.println();
  Serial.print("Connected, IP address: ");
  Serial.println(WiFi.localIP());
  Serial.print("Signal strength (RSSI): ");
  Serial.println(WiFi.RSSI());
}

// ---------- Setup and loop ----------
void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  setRelay(false);

  Serial.begin(115200);
  Serial.println();

  connectWiFi();

  // OTA also starts mDNS, so the board is reachable as garage-door.local
  otaSetup(HOSTNAME, OTA_PASSWORD);
  MDNS.addService("http", "tcp", HTTP_PORT);
  Serial.println("mDNS started: http://" + String(HOSTNAME) + ".local:" + String(HTTP_PORT));

  server.on("/light/on", handlePress);
  server.on("/light/off", handleRelease);
  server.on("/light/status", handleStatus);
  server.on("/light/reset", handleRestart);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started on port " + String(HTTP_PORT));
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost");
    setRelay(false);
    connectWiFi();
  }
  otaLoop();
  server.handleClient();
  MDNS.update();
}
