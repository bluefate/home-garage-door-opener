// HomeKit accessory information (name, maker, model) and "Identify".
#pragma once

#include <arduino_homekit_server.h>

extern homekit_service_t accessoryInfoService;

void identifySetup();  // call before the HomeKit server starts
