#pragma once

#include <Arduino.h>
// HomeKit Server
// need #include <ESP8266mDNS.h> & #include <WiFiUdp.h>
#include <arduino_homekit_server.h>
// For HomeKit constants like HOMEKIT_GARAGE_DOOR_STATE_CLOSED
#include <homekit/homekit.h>
// For working with HomeKit characteristics
#include <homekit/characteristics.h>

#include "IdentifyAccessory.h"

void setupGarageDoor(char* pairingCode);
void handleGarageDoor();
void factoryReset();

// Characteristics
//extern homekit_characteristic_t button_event;
//extern homekit_characteristic_t doorSensorState;

