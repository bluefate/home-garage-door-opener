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
};

// ================================
// CONTACT SENSOR CHARACTERISTIC
// ================================
// Apple defines CONTACT_SENSOR_STATE as:
//   0 = CONTACT_NOT_DETECTED (Door OPEN)
//   1 = CONTACT_DETECTED     (Door CLOSED)
// homekit_characteristic_t doorSensorState = {
//   .type = HOMEKIT_CHARACTERISTIC_CONTACT_SENSOR_STATE,  // 0x6A
//   .description = (char*)"Door Sensor",
//   .format = homekit_format_uint8,
//   .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_notify),
//   .value = HOMEKIT_UINT8(0)  // default to "open"
// };

// // SERVICE for the Contact Sensor
// homekit_service_t contactSensorService = {
//   .type = HOMEKIT_SERVICE_CONTACT_SENSOR,  // 0x80
//   .primary = false,
//   .characteristics = (homekit_characteristic_t*[]){
//     &doorSensorState,
//     NULL }
// };










// void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
//     bool is_on = value.bool_value;
//     Serial.print("[HomeKit] Switch set to: ");
//     Serial.println(is_on ? "ON" : "OFF");


//     // if (is_on) {
//     //     // Relay ON, Red LED ON
//     //     digitalWrite(PIN_RELAY, HIGH);
//     //     digitalWrite(PIN_RED_LED, HIGH);

//     //     // Keep relay on for ~1 second
//     //     delay(1100);

//     //     // Relay OFF, Red LED OFF
//     //     digitalWrite(PIN_RELAY, LOW);
//     //     digitalWrite(PIN_RED_LED, LOW);

//     //     // Reset switch to OFF
//     //     switch_on.value.bool_value = false;
//     //     homekit_characteristic_notify(&switch_on, switch_on.value);
//     // }
// }



// homekit_characteristic_change_callback_t on_switch_callback = {
//   .function = on_switch_on
// };

// homekit_characteristic_t switch_on = {
//   .type = HOMEKIT_CHARACTERISTIC_ON,
//   .description = (char*)"GarageDoorSwitch",
//   .format = homekit_format_bool,
//   .permissions = (homekit_permissions_t)(homekit_permissions_paired_read | homekit_permissions_paired_write | homekit_permissions_notify),
//   .value = HOMEKIT_BOOL(false),
//   .callback = &on_switch_callback
// };

// homekit_service_t switchService = {
//     //.type = HOMEKIT_SERVICE_SWITCH,
//     .primary = true,
//     .characteristics = (homekit_characteristic_t*[]){
//         &switch_on,
//         NULL
//     }
// };



// void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
//   bool is_on = value.bool_value;
//   Serial.print("[HomeKit] Switch set to: ");
//   Serial.println(is_on ? "ON" : "OFF");
// }

homekit_characteristic_t buttonEvent = {
  .type = HOMEKIT_CHARACTERISTIC_PROGRAMMABLE_SWITCH_EVENT,
  .format = homekit_format_uint8,
  .permissions = homekit_permissions_notify,
  .value = HOMEKIT_UINT8(0)  // Initial value; unused since it's stateless
};


// homekit_service_t statelessSwitchService = {
//   .type = HOMEKIT_SERVICE_STATELESS_PROGRAMMABLE_SWITCH,
//   .primary = true,
//   .characteristics = (homekit_characteristic_t*[]){
//     &button_event,
//     NULL }
// };
// homekit_service_t statelessSwitchService = HOMEKIT_SERVICE_(
//   STATELESS_PROGRAMMABLE_SWITCH,
//   .primary = true,
//   .characteristics = (homekit_characteristic_t*[]){
//     HOMEKIT_CHARACTERISTIC_(NAME, "Stateless Button"),
//     &button_event,
//     NULL
//   }
// );

homekit_service_t statelessSwitchService = {
  .type = HOMEKIT_SERVICE_STATELESS_PROGRAMMABLE_SWITCH,
  .primary = true,
  .characteristics = (homekit_characteristic_t*[]){
    &buttonEvent,
    NULL }
};



// ================================
// ACCESSORY + ACCESSORY LIST
// ================================
homekit_accessory_t accessory = {
  .id = 1,
  .category = homekit_accessory_category_switch,
  .services = (homekit_service_t*[]){
    &accessoryInfoService,
    //&switchService,
    &statelessSwitchService,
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


void trigger_switch_event(uint8_t event_type) {
  buttonEvent.value = HOMEKIT_UINT8(event_type);
  homekit_characteristic_notify(&buttonEvent, buttonEvent.value);
}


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

  static unsigned long lastTrigger = 0;
  if (millis() - lastTrigger > 5000) {
    lastTrigger = millis();
    Serial.println("[HomeKit] Trigger single press event");
    trigger_switch_event(0);  // 0 = single press
  }
}
