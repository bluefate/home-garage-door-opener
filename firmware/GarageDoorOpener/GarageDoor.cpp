#include "GarageDoor.h"
#include "LEDControl.h"
#include "Control.h"

enum DoorState {
  DOOR_OPEN = 0,
  DOOR_CLOSED = 1,
  DOOR_OPENING = 2,
  DOOR_CLOSING = 3,
  DOOR_STOPPED = 4
};



// Door obstruction detection (optional)
// --------------------------------------------------
// targetDoorStateCallback
// Called when user taps "Open" or "Close" in HomeKit
//  - 0 = Open
//  - 1 = Close
// --------------------------------------------------
void targetDoorStateCallback(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
  // value.int_value: 0=OPEN, 1=CLOSED
  uint8_t requestedState = value.int_value;
  Serial.print("[HomeKit] TargetDoorState set to: ");
  Serial.println(requestedState == DOOR_OPEN ? "OPEN" : "CLOSED");


  if (value.int_value == DOOR_OPEN) {
    Serial.println("Opening the garage door...");
    currentDoorState.value = HOMEKIT_UINT8(DOOR_OPENING);
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

    switchRelayON();  // Signal motor to open

    // currentDoorState.value = HOMEKIT_UINT8(DOOR_OPEN);
    // Serial.println("Garage door is now open.");
    // homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

  } else if (value.int_value == DOOR_CLOSED) {

    Serial.println("Closing the garage door...");
    currentDoorState.value = HOMEKIT_UINT8(DOOR_CLOSING);
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

    switchRelayON();  // Signal motor to open

    // currentDoorState.value = HOMEKIT_UINT8(DOOR_CLOSED);
    // Serial.println("Garage door is now closed.");
    // homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  }

  // ----------------------------------
  // Keep HomeKit responsive
  // ----------------------------------
  // Start a non-blocking timer for movement
  // Using delay() in targetDoorStateCallback blocks further HomeKit loops (arduino_homekit_loop()),
  // which could cause accessory unresponsiveness. Replace delays with non-blocking logic using millis().
  // unsigned long moveStartTime = millis();
  // while (millis() - moveStartTime < 2000) {
  //   arduino_homekit_loop();  // Keep HomeKit responsive
  // }
  // ----------------------------------

  // Update state after movement
  currentDoorState.value = HOMEKIT_UINT8(requestedState);
  homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  Serial.println(requestedState == DOOR_OPEN ? "Garage door is now open." : "Garage door is now closed.");




  // (1) Relay ON only when user explicitly taps open/close
  // Relay ON, Red LED ON
  // digitalWrite(PIN_RELAY, HIGH);
  // turnOnLED(LED_RED);
  // delay(1100);
  // Relay OFF, Red LED OFF
  //  digitalWrite(PIN_RELAY, LOW);
  //  turnOffLED(LED_RED);


  // (2) Mark door as moving
  // doorMoving = true;
  /// doorMoveStart = millis();

  // If request is open(0), set currentDoorState to OPENING(2)
  // If request is close(1), set currentDoorState to CLOSING(3)
  // currentDoorState.value.int_value = (requestedState == 0) ? 2 : 3;
  //   homekit_characteristic_notify(&currentDoorState, currentDoorState.value);

  // Mark the door as "OPENING" or "CLOSING" for a short time
  //if (requestedState == 0) {
  //    currentDoorState.value.int_value = 2; // 2=OPENING
  //} else {
  //    currentDoorState.value.int_value = 3; // 3=CLOSING
  //}
  //homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
}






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

homekit_characteristic_change_callback_t targetDoorStateChange = {
  .function = targetDoorStateCallback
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
  .value = HOMEKIT_UINT8(DOOR_CLOSED)
};

homekit_characteristic_t targetDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_TARGET_DOOR_STATE,
  .description = (char*)"TargetDoorState",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_paired_write | homekit_permissions_notify),
  .value = HOMEKIT_UINT8(1),  // default to CLOSED
  .callback = &targetDoorStateChange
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
// .category = homekit_accessory_category_switch,
homekit_accessory_t accessory = {
  .id = 1,
  .category = homekit_accessory_category_garage,
  .services = (homekit_service_t*[]){
    &accessoryInfoService,
    &garageDoorService,
    //x//&switchService,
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
