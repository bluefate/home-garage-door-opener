#include <Arduino.h>
#include <arduino_homekit_server.h>
#include <homekit/characteristics.h>

#include "GarageDoor.h"
#include "IdentifyAccessory.h"
#include "Door.h"
#include "Config.h"

// HomeKit numbers: CurrentDoorState 0 open, 1 closed, 2 opening, 3 closing,
// 4 stopped. TargetDoorState 0 open, 1 closed.
static const uint8_t TARGET_OPEN = 0;
static const uint8_t TARGET_CLOSED = 1;

homekit_characteristic_t currentDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_CURRENT_DOOR_STATE,
  .description = (char *)"Current Door State",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_notify),
  .value = HOMEKIT_UINT8(DOOR_CLOSED)
};

homekit_characteristic_t targetDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_TARGET_DOOR_STATE,
  .description = (char *)"Target Door State",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_paired_write | homekit_permissions_notify),
  .value = HOMEKIT_UINT8(TARGET_CLOSED)
};

homekit_characteristic_t obstructionDetected = {
  .type = HOMEKIT_CHARACTERISTIC_OBSTRUCTION_DETECTED,
  .description = (char *)"Obstruction Detected",
  .format = homekit_format_bool,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_notify),
  .value = HOMEKIT_BOOL(false)
};

homekit_characteristic_t doorName = {
  .type = HOMEKIT_CHARACTERISTIC_NAME,
  .description = (char *)"Name",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)ACCESSORY_NAME)
};

homekit_service_t garageDoorService = {
  .type = HOMEKIT_SERVICE_GARAGE_DOOR_OPENER,
  .primary = true,
  .characteristics = (homekit_characteristic_t *[]){
    &doorName,
    &currentDoorState,
    &targetDoorState,
    &obstructionDetected,
    NULL }
};

homekit_accessory_t accessory = {
  .id = 1,
  .category = homekit_accessory_category_garage,
  .services = (homekit_service_t *[]){
    &accessoryInfoService,
    &garageDoorService,
    NULL }
};

homekit_accessory_t *accessories[] = { &accessory, NULL };

homekit_server_config_t config = {
  .accessories = accessories,
  .password = NULL  // set in homekitSetup()
};

// The Home app asked to open or close. A setter (not a change callback) is
// used so that reporting a manual change back to HomeKit never presses the
// button.
static void onTargetSet(const homekit_value_t value) {
  targetDoorState.value.uint8_value = value.uint8_value;
  doorRequest(value.uint8_value == TARGET_OPEN);
}

static void report(homekit_characteristic_t &ch, uint8_t value) {
  if (ch.value.uint8_value == value) return;
  ch.value.uint8_value = value;
  homekit_characteristic_notify(&ch, ch.value);
}

static void reportDoor() {
  report(currentDoorState, doorState());
  report(targetDoorState, doorTargetOpen() ? TARGET_OPEN : TARGET_CLOSED);

  bool problem = doorProblem();
  if (obstructionDetected.value.bool_value != problem) {
    obstructionDetected.value.bool_value = problem;
    homekit_characteristic_notify(&obstructionDetected, obstructionDetected.value);
  }
}

void homekitSetup(const char *setupCode) {
  currentDoorState.value.uint8_value = doorState();
  targetDoorState.value.uint8_value = doorTargetOpen() ? TARGET_OPEN : TARGET_CLOSED;
  targetDoorState.setter = onTargetSet;
  identifySetup();

  config.password = (char *)setupCode;
  arduino_homekit_setup(&config);
  Serial.println("[HomeKit] Ready to pair");
}

void homekitLoop() {
  arduino_homekit_loop();
  reportDoor();
}

void homekitReset() { homekit_server_reset(); }
