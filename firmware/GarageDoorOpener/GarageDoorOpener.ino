// Garage door opener for Apple HomeKit: a NodeMCU (ESP8266) with a relay wired
// across the opener's wall-button terminals and two reed switches that tell
// when the door is fully closed and fully open.
//
// In the Home app it shows up as a garage door: tap it to open or close, and
// it shows Open, Closed, Opening or Closing from the sensors, including when
// the door is moved with the wall button or a remote.
//
// Pins and timings: Config.h. Wi-Fi, OTA password and HomeKit setup code:
// secrets.h (copy secrets.example.h). Needs the Arduino-HomeKit-ESP8266
// library by Mixiaoxiao.
//
// Serial commands (115200 baud): status, test, relay, reset

#include <ESP8266WiFi.h>

#include "secrets.h"
#include "Config.h"
#include "Door.h"
#include "StatusLed.h"
#include "GarageDoor.h"
#include "OTAUpdate.h"

static unsigned long wifiLostAt = 0;

static void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.hostname(DEVICE_NAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > 30000) {
      Serial.println("\n[WiFi] No connection, restarting");
      ESP.restart();
    }
    ledLoop(LED_PROBLEM);
    delay(100);
    Serial.print(".");
  }
  Serial.printf("\n[WiFi] Connected, IP %s\n", WiFi.localIP().toString().c_str());
}

// Wi-Fi reconnects by itself; restart only if it stays down a long time.
static bool wifiOk() {
  if (WiFi.status() == WL_CONNECTED) {
    wifiLostAt = 0;
    return true;
  }
  if (wifiLostAt == 0) {
    wifiLostAt = millis();
    Serial.println("[WiFi] Connection lost");
  } else if (millis() - wifiLostAt > WIFI_RESTART_MS) {
    Serial.println("[WiFi] Still down, restarting");
    ESP.restart();
  }
  return false;
}

static void handleSerial() {
  if (!Serial.available()) return;
  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command == "status") {
    doorPrintStatus();
    Serial.printf("[Status] Wi-Fi %s, IP %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "down",
                  WiFi.localIP().toString().c_str());
  } else if (command == "test") {
    Serial.println("[Test] LEDs: green, red, blue");
    ledTest();
  } else if (command == "relay") {
    doorPressButton();
  } else if (command == "reset") {
    Serial.println("[HomeKit] Forgetting all pairings and restarting");
    homekitReset();
    delay(1000);
    ESP.restart();
  } else if (command.length()) {
    Serial.println("Commands: status, test, relay, reset");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n[Setup] Garage door starting");

  ledSetup();
  doorSetup();
  connectWiFi();
  otaSetup(DEVICE_NAME, OTA_PASSWORD);
  homekitSetup(HOMEKIT_SETUP_CODE);
  doorPrintStatus();
}

void loop() {
  otaLoop();
  doorLoop();
  homekitLoop();
  handleSerial();

  bool wifiUp = wifiOk();
  DoorState state = doorState();
  LedMode mode = LED_OK;
  if (state == DOOR_OPENING || state == DOOR_CLOSING) mode = LED_MOVING;
  if (doorProblem() || !wifiUp) mode = LED_PROBLEM;
  ledLoop(mode);
}
