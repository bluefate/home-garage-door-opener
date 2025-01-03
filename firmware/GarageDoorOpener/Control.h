#pragma once

#include <Arduino.h>
#include "LEDControl.h"
#include "GarageDoor.h"

inline unsigned long lastSensorCheck = 0;
inline unsigned long relayStartTime = 0;  // Tracks when relay was turned ON
inline bool relayActive = false;          // Tracks if relay is currently active


// Global variables to track the sensor state
inline bool sensorState = false;  // Previous state of the door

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
inline bool isDoorClosed() {
  // return (digitalRead(PIN_REED_SENSOR) == LOW);
  return sensorState;
}



// Function to switch the relay
inline void pulseRelay() {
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
  // if (relayActive) {
  //   Serial.print("[DEBUG] Time difference: ");
  //   Serial.println(millis() - relayStartTime);
  // }

  // Check if relay is active and enough time has passed to turn it OFF
  if (relayActive && millis() - relayStartTime >= 1100) {

    // Turn relay OFF
    digitalWrite(PIN_RELAY, LOW);
    turnOffLED(RED);
    relayActive = false;  // Reset state
    Serial.println("[RELAY] Turned OFF after 1100 ms.");
  }
}


inline void handleSensor() {

  const unsigned long sensorCheckInterval = 2000;  // Check the sensor every 500ms

  if (millis() - lastSensorCheck >= sensorCheckInterval) {
    lastSensorCheck = millis();

    // Read the current state of the sensor
    bool currentSensorState = (digitalRead(PIN_REED_SENSOR) == LOW);

    // Check if the state has changed
    if (currentSensorState != sensorState) {
      sensorState = currentSensorState;  // Update the last known state

      // Log the state change
      Serial.println(String("[SENSOR] Sensor is ") + (isDoorClosed() ? "Closed" : "Open"));
    }
  }
}
