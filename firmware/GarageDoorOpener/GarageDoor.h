#pragma once

#include <Arduino.h>
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>

#include "IdentifyAccessory.h"

void setupGarageDoor(char* pairingCode);
void handleGarageDoor();

// Characteristics
extern homekit_characteristic_t currentDoorState;
extern homekit_characteristic_t targetDoorState;
extern homekit_characteristic_t obstructionDetected;
