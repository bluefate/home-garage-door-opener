#include <Arduino.h>
#include <homekit/characteristics.h>

#include "IdentifyAccessory.h"
#include "StatusLed.h"
#include "Config.h"

// The Home app's "Identify" blinks the blue LED on the board.
static void onIdentify(const homekit_value_t value) {
  Serial.println("[HomeKit] Identify");
  ledIdentify();
}

homekit_characteristic_t nameChar = {
  .type = HOMEKIT_CHARACTERISTIC_NAME,
  .description = (char *)"Name",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)ACCESSORY_NAME)
};

homekit_characteristic_t manufacturerChar = {
  .type = HOMEKIT_CHARACTERISTIC_MANUFACTURER,
  .description = (char *)"Manufacturer",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)"DIY")
};

homekit_characteristic_t serialNumberChar = {
  .type = HOMEKIT_CHARACTERISTIC_SERIAL_NUMBER,
  .description = (char *)"Serial Number",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)"001")
};

homekit_characteristic_t modelChar = {
  .type = HOMEKIT_CHARACTERISTIC_MODEL,
  .description = (char *)"Model",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)"ESP8266 NodeMCU")
};

homekit_characteristic_t firmwareChar = {
  .type = HOMEKIT_CHARACTERISTIC_FIRMWARE_REVISION,
  .description = (char *)"Firmware Revision",
  .format = homekit_format_string,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
  .value = HOMEKIT_STRING((char *)"1.0.0")
};

homekit_characteristic_t identifyChar = {
  .type = HOMEKIT_CHARACTERISTIC_IDENTIFY,
  .description = (char *)"Identify",
  .format = homekit_format_bool,
  .permissions = (homekit_permissions_t)(homekit_permissions_paired_write),
  .value = HOMEKIT_BOOL(false)
};

homekit_service_t accessoryInfoService = {
  .type = HOMEKIT_SERVICE_ACCESSORY_INFORMATION,
  .primary = false,
  .characteristics = (homekit_characteristic_t *[]){
    &nameChar,
    &manufacturerChar,
    &serialNumberChar,
    &modelChar,
    &firmwareChar,
    &identifyChar,
    NULL }
};

void identifySetup() { identifyChar.setter = onIdentify; }
