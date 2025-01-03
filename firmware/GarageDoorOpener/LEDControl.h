#pragma once

#include <Arduino.h>

// ------------- Pins -------------
const int PIN_BLUE_LED = LED_BUILTIN;
const int PIN_GREEN_LED = D1;
const int PIN_RED_LED = D2;

enum LEDColor {
  BLUE,
  GREEN,
  RED,
  UNKNOWN
};


inline int getLedPin(LEDColor color) {
  switch (color) {
    case BLUE:
      return PIN_BLUE_LED;
    case GREEN:
      return PIN_GREEN_LED;
    case RED:
      return PIN_RED_LED;
    default:
      return -1;  // Invalid color
  }
}

inline const char* getLedColor(const int pin) {
  switch (pin) {
    case PIN_BLUE_LED:
      return "BLUE";
    case PIN_GREEN_LED:
      return "GREEN";
    case PIN_RED_LED:
      return "RED";
    default:
      return "UNKNOWN";  // Invalid color
  }
}

inline void digitalWriteForLED(const int pin, bool state) {

  if (pin == PIN_BLUE_LED) {
    digitalWrite(pin, !state);
  } else {
    digitalWrite(pin, state);
  }

  // Log the LED color and state
  const char* colorName = getLedColor(pin);
  const char* stateName = state ? "ON" : "OFF";
  Serial.println(String("[LED] ") + colorName + " LED is " + stateName);
}


inline void setupLEDs() {
  pinMode(PIN_BLUE_LED, OUTPUT);
  pinMode(PIN_GREEN_LED, OUTPUT);
  pinMode(PIN_RED_LED, OUTPUT);

  digitalWriteForLED(PIN_GREEN_LED, HIGH);
  digitalWriteForLED(PIN_RED_LED, HIGH);
  digitalWriteForLED(PIN_BLUE_LED, HIGH);
}



inline void turnOnLED(LEDColor color) {
  int pin = getLedPin(color);
  digitalWriteForLED(pin, HIGH);
}

inline void turnOffLED(LEDColor color) {
  int pin = getLedPin(color);
  digitalWriteForLED(pin, LOW);
}

inline void toggleLED(LEDColor color) {
  int pin = getLedPin(color);
  int state = digitalRead(pin);
  digitalWriteForLED(pin, !state);
}


inline void flashLED(LEDColor color, int times = 2, int delayMs = 250) {
  int pin = getLedPin(color);

  if ((times <= 0) || (times > 10)) {
    times = 2;
  }

  Serial.printf("[LED] Flashing %s: %u times.", getLedColor(pin), times);
  for (int i = 0; i < times; i++) {
    digitalWriteForLED(pin, HIGH);
    delay(delayMs);
    digitalWriteForLED(pin, LOW);
    delay(delayMs);
  }
}
