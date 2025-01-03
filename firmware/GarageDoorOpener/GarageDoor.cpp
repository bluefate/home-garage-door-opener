#include "GarageDoor.h"
#include "LEDControl.h"
#include "Control.h"

//#define HOMEKIT_LOG_LEVEL 0
//#define HOMEKIT_LOG_LEVEL HOMEKIT_NO_LOG
//#define HOMEKIT_LOG_LEVEL HOMEKIT_LOG_ERROR
// #define HOMEKIT_LOG_LEVEL HOMEKIT_LOG_INFO
// #define HOMEKIT_LOG_LEVEL HOMEKIT_LOG_DEBUG

enum DoorState {
  DOOR_OPEN = 0,
  DOOR_CLOSED = 1,
  DOOR_OPENING = 2,
  DOOR_CLOSING = 3,
  DOOR_STOPPED = 4
};

inline unsigned long doorOperationStartTime = 0;
inline bool doorIsMoving = false;

// void notifyStateChange(bool isClosed) {
//   uint8_t state = isClosed ? DOOR_CLOSED : DOOR_OPEN;

//   // Update both current and target for manual changes
//   homekit_characteristic_notify(&currentDoorState, HOMEKIT_UINT8(state));
//   homekit_characteristic_notify(&targetDoorState, HOMEKIT_UINT8(state));
// }

// // Called periodically to check door state changes (for manual operation)
// void checkDoorState() {
//   static bool lastDoorState = false;  // Store last known state
//   bool doorState = isDoorClosed();

//   // If state changed from last check, it was manual operation
//   if (doorState != lastDoorState) {
//     notifyStateChange(doorState);
//     lastDoorState = doorState;
//   }
// }


// Door obstruction detection (optional)
// --------------------------------------------------
// Called when user taps "Open" or "Close" in HomeKit
//  - 0 = Open
//  - 1 = Close
// --------------------------------------------------
// This reports the actual, physical state of the door as it moves
// Typically you'd update this as the door moves through states like:
//  OPENING → OPEN (when opening) or CLOSING → CLOSED (when closing)
// Reports what is ACTUALLY happening
// // // void currentDoorStateCallback(homekit_characteristic_t* ch, homekit_value_t value, void* context) {

// // //   Serial.print("[HomeKit] currentDoorStateCallback: XXXXXXXXXXXXXX ");
// // //   // // Since we only have open/closed states, we just reflect the sensor state
// // //   // bool isClosed = isDoorClosed();
// // //   // uint8_t state = isClosed ? DOOR_CLOSED : DOOR_OPEN;

// // //   // ch->value.uint8_value = state;
// // // }

// void onCurrentDoorStateChange(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
//   Serial.print("[HomeKit] currentDoorStateCallback: ");
//   uint8_t currentState = value.uint8_value;
//   Serial.println(currentState);

//   if (currentState == DOOR_OPENING) {
//     Serial.println("Door is Opening...");
//   } else if (currentState == DOOR_CLOSING) {
//     Serial.println("Door is Closing...");
//   } else if (currentState == DOOR_OPEN) {
//     Serial.println("Door is Open");
//   } else if (currentState == DOOR_CLOSED) {
//     Serial.println("Door is Closed");
//   }
// }


// This happens immediately when you tap the button
// It receives the desired state you're requesting (OPEN or CLOSE)
// This is your opportunity to start the physical door movement (activate motor, etc.)
// Receives what the user WANTS to happen
void onTargetDoorStateChange(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
  Serial.println("[HomeKit] targetDoorStateCallback: ");
  uint8_t targetState = value.uint8_value;
  Serial.println(targetState);

  if (targetState == DOOR_OPEN) {
    Serial.println("Opening Garage Door");
    pulseRelay();
    currentDoorState.value.int_value = DOOR_OPENING;
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
    doorOperationStartTime = millis();
    doorIsMoving = true;

  } else if (targetState == DOOR_CLOSED) {
    Serial.println("Closing Garage Door");
    pulseRelay();
    currentDoorState.value.int_value = DOOR_CLOSING;
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
    doorOperationStartTime = millis();
    doorIsMoving = true;
  } else  {
     Serial.println("xxxxxxxxxxxxxxxxxxxxxxx");
  }
}

void handleDoorState() {
  bool doorClosed = isDoorClosed();


  // Check if door sensor state conflicts with current HomeKit state
  if (!doorIsMoving) {


    if (doorClosed && currentDoorState.value.int_value != DOOR_CLOSED) {
      currentDoorState.value.int_value = DOOR_CLOSED;
      Serial.println("Garage Door state corrected: Closed");
      homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
    } else if (!doorClosed && currentDoorState.value.int_value != DOOR_OPEN) {
      currentDoorState.value.int_value = DOOR_OPEN;
      Serial.println("Garage Door state corrected: Open");
      homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
    }
  }
  if (doorIsMoving && millis() - doorOperationStartTime >= 5000) {  // Simulated 5s door movement
    doorIsMoving = false;

    // Finalize door state based on sensor
    if (currentDoorState.value.int_value == DOOR_OPENING) {
      if (doorClosed) {
        currentDoorState.value.int_value = DOOR_CLOSED;
        Serial.println("Error: Door did not open as expected.");
      } else {
        currentDoorState.value.int_value = DOOR_OPEN;
        Serial.println("Garage Door is now Open");
      }
    } else if (currentDoorState.value.int_value == DOOR_CLOSING) {
      if (!doorClosed) {
        currentDoorState.value.int_value = DOOR_OPEN;
        Serial.println("Error: Door did not close as expected.");
      } else {
        currentDoorState.value.int_value = DOOR_CLOSED;
        Serial.println("Garage Door is now Closed");
      }
    }
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

  // } else if (doorClosed && currentDoorState.value.int_value == DOOR_OPENING) {
  //   // Manually closed during opening
  //   doorIsMoving = false;
  //   currentDoorState.value.int_value = DOOR_CLOSED;
  //   Serial.println("Manual correction during opening: Garage Door is now Closed");
  //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

  // } else if (!doorClosed && currentDoorState.value.int_value == DOOR_CLOSING) {
  //   // Manually opened during closing
  //   doorIsMoving = false;
  //   currentDoorState.value.int_value = DOOR_OPEN;
  //   Serial.println("Manual correction during closing: Garage Door is now Open");
  //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  }
}


// void handleDoorState() {
//     if (doorIsMoving && millis() - doorOperationStartTime >= 5000) { // Simulated 5s door movement
//         doorIsMoving = false;

//         if (currentDoorState.value.int_value == DOOR_OPENING) {
//             currentDoorState.value.int_value = DOOR_OPEN;
//             Serial.println("Garage Door is now Open");
//         } else if (currentDoorState.value.int_value == DOOR_CLOSING) {
//             currentDoorState.value.int_value = DOOR_CLOSED;
//             Serial.println("Garage Door is now Closed");
//         }

//         homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//     }
// }

// // bool currentlyClosed = !isDoorClosed();
// // Serial.print(currentlyClosed);
// static bool garageDoorOpen = false;



// if (targetState == DOOR_OPEN) {
//   Serial.println("Opening Garage Door");
//   pulseRelay();
//   garageDoorOpen = true;

// } else if (targetState == DOOR_CLOSED) {
//   Serial.println("Closing Garage Door");
//   pulseRelay();
//   garageDoorOpen = false;
// }


// if (targetState == DOOR_CLOSED) {
//   // Door is already closed, do nothing
//   Serial.println("----------REMAIN CLOSED");

// } else if (targetState == DOOR_OPEN) {
//   // Door is closed, start opening
//   pulseRelay();  // Activate relay to open the door
//   Serial.println("----------RUN MOTOR DOOR_OPENING");
//   currentDoorState.value.int_value = DOOR_OPENING;
//   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

// } else if (targetState == DOOR_OPEN) {
//   // Door is already open, do nothing
//   Serial.println("----------REMAIN OPEN");

// } else if (targetState == DOOR_CLOSED) {
//   // Door is open, start closing
//   pulseRelay();  // Activate relay to close the door
//   Serial.println("----------RUN MOTOR DOOR_CLOSING");
//   currentDoorState.value.int_value = DOOR_CLOSING;
//   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

// } else {
//   Serial.println("----------UNKNOWN STATE");
// }
// }





//   // value.int_value: 0=OPEN, 1=CLOSED
//   uint8_t requestedState = value.int_value;
//   Serial.print("[HomeKit] TargetDoorState set to: ");
//   Serial.println(requestedState == DOOR_OPEN ? "OPEN" : "CLOSED");

//   if (value.int_value == DOOR_OPEN) {
//     Serial.println("Opening the garage door...");
//     currentDoorState.value = HOMEKIT_UINT8(DOOR_OPENING);
//     homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

//     pulseRelay();  // Signal motor to open

//     // currentDoorState.value = HOMEKIT_UINT8(DOOR_OPEN);
//     // Serial.println("Garage door is now open.");
//     // homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

//   } else if (value.int_value == DOOR_CLOSED) {

//     Serial.println("Closing the garage door...");
//     currentDoorState.value = HOMEKIT_UINT8(DOOR_CLOSING);
//     homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

//     pulseRelay();  // Signal motor to open

//     // currentDoorState.value = HOMEKIT_UINT8(DOOR_CLOSED);
//     // Serial.println("Garage door is now closed.");
//     // homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//   }

//   // ----------------------------------
//   // Keep HomeKit responsive
//   // ----------------------------------
//   // Start a non-blocking timer for movement
//   // Using delay() in targetDoorStateCallback blocks further HomeKit loops (arduino_homekit_loop()),
//   // which could cause accessory unresponsiveness. Replace delays with non-blocking logic using millis().
//   // unsigned long moveStartTime = millis();
//   // while (millis() - moveStartTime < 2000) {
//   //   arduino_homekit_loop();  // Keep HomeKit responsive
//   // }
//   // ----------------------------------

//   // Update state after movement
//   currentDoorState.value = HOMEKIT_UINT8(requestedState);
//   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//   Serial.println(requestedState == DOOR_OPEN ? "Garage door is now open." : "Garage door is now closed.");




//   // (1) Relay ON only when user explicitly taps open/close
//   // Relay ON, Red LED ON
//   // digitalWrite(PIN_RELAY, HIGH);
//   // turnOnLED(LED_RED);
//   // delay(1100);
//   // Relay OFF, Red LED OFF
//   //  digitalWrite(PIN_RELAY, LOW);
//   //  turnOffLED(LED_RED);


//   // (2) Mark door as moving
//   // doorMoving = true;
//   /// doorMoveStart = millis();

//   // If request is open(0), set currentDoorState to OPENING(2)
//   // If request is close(1), set currentDoorState to CLOSING(3)
//   // currentDoorState.value.int_value = (requestedState == 0) ? 2 : 3;
//   //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

//   // Mark the door as "OPENING" or "CLOSING" for a short time
//   //if (requestedState == 0) {
//   //    currentDoorState.value.int_value = 2; // 2=OPENING
//   //} else {
//   //    currentDoorState.value.int_value = 3; // 3=CLOSING
//   //}
//   //homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
// }




// homekit_service_t garageDoorService = HOMEKIT_SERVICE_(GARAGE_DOOR_OPENER,
//                                                        .primary = true,
//                                                        .characteristics = (homekit_characteristic_t*[]){
//                                                          &currentDoorState,
//                                                          &targetDoorState,
//                                                          &obstructionDetected,
//                                                          NULL });

// Garage door services
homekit_service_t garageDoorService = {
  .type = HOMEKIT_SERVICE_GARAGE_DOOR_OPENER,
  .primary = true,
  .characteristics = (homekit_characteristic_t*[]){
    &currentDoorState,
    &targetDoorState,
    &obstructionDetected,
    NULL }
};




//x//homekit_characteristic_change_callback_t on_switch_callback = {
//x//  .function = on_switch_on
//x//};

// homekit_characteristic_change_callback_t currentDoorStateChange = {
//   .function = onCurrentDoorStateChange
// };

homekit_characteristic_change_callback_t targetDoorState_Callback = {
  .function = onTargetDoorStateChange
};

//x//homekit_characteristic_t switch_on = {
//x//    .type = HOMEKIT_CHARACTERISTIC_ON,
//x//    .description = (char*)"GarageDoorSwitch",
//x//    .format = homekit_format_bool,
//x//    .permissions = (homekit_permissions_t)(
//x//        homekit_permissions_paired_read |
//x//        homekit_permissions_paired_write |
//x//        homekit_permissions_notify
//x//    ),
//x//    .value = HOMEKIT_BOOL(false),
//x//    .callback = &on_switch_callback
//x//};


homekit_characteristic_t currentDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_CURRENT_DOOR_STATE,
  .description = (char*)"CurrentDoorState",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_notify),
  .value = HOMEKIT_UINT8(DOOR_CLOSED)  //,
  //.callback = &currentDoorStateChange
};
homekit_characteristic_t targetDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_TARGET_DOOR_STATE,
  .description = (char*)"TargetDoorState",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_paired_write | homekit_permissions_notify),
  .value = HOMEKIT_UINT8(DOOR_CLOSED),
  .callback = &targetDoorState_Callback
};
homekit_characteristic_t obstructionDetected = {
  .type = HOMEKIT_CHARACTERISTIC_OBSTRUCTION_DETECTED,
  .description = (char*)"Obstruction",
  .format = homekit_format_bool,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_notify),
  .value = HOMEKIT_BOOL(false)
};



// ================================
// ACCESSORY + ACCESSORY LIST
// ================================
homekit_accessory_t accessory = {
  .id = 1,
  // .category = homekit_accessory_category_switch,
  .category = homekit_accessory_category_garage,
  .services = (homekit_service_t*[]){
    &accessoryInfoService,
    &garageDoorService,
    //&switchService,
    //&contactSensorService, // <-- Add the contact sensor service
    NULL }
};


// ================================
// HOMEKIT SERVER CONFIG
// ================================
homekit_accessory_t* accessories[] = {
  &accessory,
  NULL
};
homekit_server_config_t config = {
  .accessories = accessories,
  .password = NULL  // Dynamically set from the pairingCode parameter
};


void factoryReset() {
  homekit_server_reset();  // Reset HomeKit pairing data
}

void setupGarageDoor(char* pairingCode) {

  // Assign the pairing code dynamically
  config.password = pairingCode;

  arduino_homekit_setup(&config);
  Serial.println("[HomeKit] Server started.");
}


// HomeKit server needs to be continuously polled
void handleGarageDoor() {

  arduino_homekit_loop();

  // static unsigned long lastdoorSensorCheck = 0;
  // if (millis() - lastdoorSensorCheck > 2000) {  // Check sensor every 500ms
  //   lastdoorSensorCheck = millis();

  //   bool isClosed = isDoorClosed();
  //   Serial.println(String("[DOOR] Door Sensor is ") + (isClosed ? "Closed" : "Open"));



  // if (currentDoorState.value.int_value == DOOR_OPEN && isClosed) {
  //   // Door manually closed
  //   currentDoorState.value = HOMEKIT_UINT8(DOOR_CLOSED);
  //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  //   targetDoorState.value = HOMEKIT_UINT8(DOOR_CLOSED);
  //   homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
  //   Serial.println("[GarageDoor] Door manually closed.");

  // } else if (currentDoorState.value.int_value == DOOR_CLOSED && !isClosed) {
  //   // Door manually opened
  //   currentDoorState.value = HOMEKIT_UINT8(DOOR_OPEN);
  //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  //   targetDoorState.value = HOMEKIT_UINT8(DOOR_OPEN);
  //   homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
  //   Serial.println("[GarageDoor] Door manually opened.");
  // }
  // }
}
