#pragma once

#include <Arduino.h>
#include "LEDControl.h"

static unsigned long relayStartTime = 0;  // Tracks when relay was turned ON
static bool relayActive = false;          // Tracks if relay is currently active

// ------------- Pins -------------
const int PIN_REED_SENSOR = D5;  // Magnetic door sensor
const int PIN_RELAY = D6;

// Function to initialize the pins
inline void setupControl() {
  //pinMode(PIN_REED_SENSOR,  INPUT);
  pinMode(PIN_REED_SENSOR, INPUT_PULLUP);  // enable the internal pull-up resistor instead of using 10kΩ
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, LOW);
}



// Helper to read the sensor (HIGH=closed, LOW=open)
static inline bool isDoorClosed() {
  return (digitalRead(PIN_REED_SENSOR) == LOW);
}

// Function to switch the relay
inline void switchRelayON() {
  return;
  if (!relayActive) {
    // Turn relay ON
    digitalWrite(PIN_RELAY, HIGH);
    turnOnLED(RED);
    relayStartTime = millis();  // Record start time
    relayActive = true;
    Serial.println("[RELAY] Turned ON.");
  }
}

inline void handleRelay() {
  return;
  // Check if relay is active and enough time has passed to turn it OFF
  if (relayActive && millis() - relayStartTime >= 1100) {
    // Turn relay OFF
    digitalWrite(PIN_RELAY, LOW);
    turnOffLED(RED);
    relayActive = false;  // Reset state
    Serial.println("[RELAY] Turned OFF after 1100 ms.");
  }
}


// void handleControl() {


//   static unsigned long lastSensorCheck = 0;
//   if (millis() - lastSensorCheck > 5000) {  // Check sensor every 500ms
//     lastSensorCheck = millis();

//     bool isClosed = isDoorClosed();
//     Serial.println(String("[SENSOR] Door Sensor is ") + (isClosed ? "Closed" : "Open"));

//   }

// }