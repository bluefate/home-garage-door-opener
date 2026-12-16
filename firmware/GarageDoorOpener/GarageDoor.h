// HomeKit garage door opener accessory (Arduino-HomeKit-ESP8266 library).
#pragma once

void homekitSetup(const char *setupCode);
void homekitLoop();   // runs the HomeKit server and reports door changes
void homekitReset();  // forget all pairings
