// The garage door, as seen by the two reed switches, and the relay that
// presses the opener's button.
//
//   closed sensor made          -> CLOSED
//   open sensor made            -> OPEN
//   neither made, left CLOSED   -> OPENING
//   neither made, left OPEN     -> CLOSING
//
// A problem is flagged (red LED, HomeKit "obstruction") when both sensors are
// made at once, when the door doesn't leave its sensor after a button press,
// or when it doesn't reach a sensor within TRAVEL_TIMEOUT_MS. It clears when a
// sensor changes or on the next command.
#pragma once

#include <Arduino.h>

// Same numbers as HomeKit's CurrentDoorState
enum DoorState : uint8_t {
  DOOR_OPEN = 0,
  DOOR_CLOSED = 1,
  DOOR_OPENING = 2,
  DOOR_CLOSING = 3,
  DOOR_STOPPED = 4
};

void doorSetup();
void doorLoop();

DoorState doorState();
bool doorTargetOpen();        // where the door is, or is heading
bool doorProblem();
const char *doorProblemText();
const char *doorStateText(DoorState state);

void doorRequest(bool open);  // HomeKit command: press the button if needed
void doorPressButton();       // press the button once, no questions asked
void doorPrintStatus();
