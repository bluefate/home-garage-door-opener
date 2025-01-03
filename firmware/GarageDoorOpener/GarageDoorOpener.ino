#include <Arduino.h>
#include "LEDControl.h"
#include "Control.h"
#include "WiFiFunctions.h"
#include "OTAUpdate.h"
#include "GarageDoor.h"


// ================================
// CONFIG
// ================================

// ------------- WIFI -------------
const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASSWORD = "your-wifi-password";

// Optional OTA hostname and password
const char* otaHostname = "My Garage Door";
const char* otaPassword = "303-03-303";


// ------------- HomeKit -------------
// HomeKit pairing code, e.g. 303-03-303
char pairing_Code[] = "303-03-303";


// ------------- Globals -------------
bool systemReady = false;


// ================================
// SETUP & LOOP
// ================================

// ------------- setup -------------
void setup() {
  Serial.begin(115200);
  Serial.printf("CPU Frequency: %u MHz\n", ESP.getCpuFreqMHz());

  Serial.println("\n[Setup] Starting...");

  // Initialize LEDs
  setupLEDs();

  // Initialize Control
  setupControl();

  // Initialize Wi-Fi
  setupWiFi(WIFI_SSID, WIFI_PASSWORD);

  // Initialize OTA
  setupOTA(otaHostname, otaPassword);

  // Setup HomeKit for the garage door
  setupGarageDoor(pairing_Code);
  //checkDoorState();

  systemReady = true;
  turnOffLED(BLUE);
  turnOffLED(GREEN);
  turnOffLED(RED);
  Serial.println("\n[Setup] Setup complete");
  flashLED(BLUE);
}

// ------------- Loop -------------
void loop() {

  // test
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');

    if (command == "test") {
      Serial.println("[TEST] Running Test on LEDs");
      flashLED(BLUE);
      flashLED(RED);
      flashLED(GREEN);
    } else if (command == "relay") {
      Serial.println("[TEST] Running Test on Relay");
      pulseRelay();
    } else if (command == "reset") {
      Serial.println("[RESET] Factory Reset");
      factoryReset();
      delay(1000);  // Give time for reset
      ESP.restart();
    }
  }

  handleOTA();

  handleGarageDoor();

  handleSensor();
  handleRelay();
}
