// Pins and timings. Change these to match your build.
#pragma once

#include <Arduino.h>

// Name on the network (OTA and Wi-Fi) and in the Home app
#define DEVICE_NAME "garage-door"
#define ACCESSORY_NAME "Garage Door"

// Pins (NodeMCU labels)
const uint8_t PIN_RELAY         = D6;  // relay module IN
const uint8_t PIN_SENSOR_CLOSED = D5;  // reed switch at the bottom: made when the door is fully closed
const uint8_t PIN_SENSOR_OPEN   = D7;  // reed switch at the top: made when the door is fully open
const uint8_t PIN_LED_GREEN     = D1;  // through a 220 ohm resistor to GND
const uint8_t PIN_LED_RED       = D2;  // through a 220 ohm resistor to GND
const uint8_t PIN_LED_BLUE      = LED_BUILTIN;  // on the board, lit when LOW

// Timings (milliseconds)
const unsigned long PRESS_MS          = 1100;   // how long the relay holds the button
const unsigned long TRAVEL_TIMEOUT_MS = 30000;  // door must reach a sensor within this time
const unsigned long DEBOUNCE_MS       = 50;     // a sensor must be steady this long to count
const unsigned long WIFI_RESTART_MS   = 300000; // restart if Wi-Fi stays down this long
