// Status LEDs, updated from loop() without delay():
//   green solid     working, door open or closed
//   green flashing  door opening or closing
//   red flashing    problem (see Door.h), or no Wi-Fi
//   blue blinking   HomeKit "Identify"
#pragma once

enum LedMode { LED_OK, LED_MOVING, LED_PROBLEM };

void ledSetup();
void ledLoop(LedMode mode);
void ledIdentify();  // blink the blue LED a few times
void ledTest();      // flash every LED once (blocking, serial test only)
