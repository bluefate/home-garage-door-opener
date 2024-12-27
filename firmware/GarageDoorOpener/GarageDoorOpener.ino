#include <Arduino.h>

// Pin definitions
#define PIN_GREEN_LED D1
#define PIN_RED_LED   D2
#define PIN_RELAY     D6

void setup() {
  // Set pin modes
  pinMode(PIN_GREEN_LED, OUTPUT);
  pinMode(PIN_RED_LED,   OUTPUT);
  pinMode(PIN_RELAY,     OUTPUT);

  // Initially turn everything off
  digitalWrite(PIN_GREEN_LED, LOW);
  digitalWrite(PIN_RED_LED,   LOW);
  digitalWrite(PIN_RELAY,     LOW);

  // For debugging (optional)
  Serial.begin(115200);
  Serial.println("Setup complete. Pins configured.");
}

void loop() {
  // We'll add HomeKit and relay logic next
  // Right now, this just keeps the LEDs and relay off.
}
