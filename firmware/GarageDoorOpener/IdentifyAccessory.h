#pragma once

#include <Arduino.h>
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>

#include "LEDControl.h"

// Declaration of the identify callback
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context);

// Declare the service for accessory information
extern homekit_service_t accessoryInfoService;
