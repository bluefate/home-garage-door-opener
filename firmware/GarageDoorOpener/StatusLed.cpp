#include "StatusLed.h"
#include "Config.h"

static unsigned long identifyUntil = 0;

static void blue(bool on) { digitalWrite(PIN_LED_BLUE, on ? LOW : HIGH); }

void ledSetup() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_RED, LOW);
  blue(false);
}

void ledLoop(LedMode mode) {
  unsigned long now = millis();
  bool slowBlink = (now / 500) % 2;  // 1 Hz
  bool fastBlink = (now / 250) % 2;  // 2 Hz

  digitalWrite(PIN_LED_GREEN, mode == LED_OK || (mode == LED_MOVING && slowBlink));
  digitalWrite(PIN_LED_RED, mode == LED_PROBLEM && fastBlink);
  blue(now < identifyUntil && fastBlink);
}

void ledIdentify() { identifyUntil = millis() + 3000; }

void ledTest() {
  const uint8_t pins[] = { PIN_LED_GREEN, PIN_LED_RED };
  for (uint8_t pin : pins) {
    digitalWrite(pin, HIGH);
    delay(400);
    digitalWrite(pin, LOW);
  }
  blue(true);
  delay(400);
  blue(false);
}
