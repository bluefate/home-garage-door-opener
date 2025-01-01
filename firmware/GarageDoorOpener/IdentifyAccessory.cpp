#include "IdentifyAccessory.h"

// ------------- Identify -------------
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    Serial.println("[HomeKit] Identify requested");
    // Blink RED LED 5 times
    flashLED(RED, 5, 300);
}


// ================================
// SERVICES DEFINITION
// ================================
homekit_characteristic_change_callback_t identify_callback = { 
  .function = identifyAccessory 
};


// ================================
// ACCESSORY INFO CHARACTERISTICS
// ================================
homekit_characteristic_t nameChar = {
    .type = HOMEKIT_CHARACTERISTIC_NAME,
    .description = (char*)"Name",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"My Garage Door")
};
homekit_characteristic_t manufacturerChar = {
    .type = HOMEKIT_CHARACTERISTIC_MANUFACTURER,
    .description = (char*)"Manufacturer",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"Bluefate")
};
homekit_characteristic_t serialNumberChar = {
    .type = HOMEKIT_CHARACTERISTIC_SERIAL_NUMBER,
    .description = (char*)"SerialNumber",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"001")
};
homekit_characteristic_t modelChar = {
    .type = HOMEKIT_CHARACTERISTIC_MODEL,
    .description = (char*)"Model",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"ESP8266_NodeMCU")
};
homekit_characteristic_t firmwareChar = {
    .type = HOMEKIT_CHARACTERISTIC_FIRMWARE_REVISION,
    .description = (char*)"Firmware",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"0.1")
};

homekit_characteristic_t identifyChar = {
    .type = HOMEKIT_CHARACTERISTIC_IDENTIFY,
    .description = (char*)"Identify",
    .format = homekit_format_bool,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_write),
    .value = HOMEKIT_BOOL(false),
    .callback = &identify_callback
};







homekit_service_t accessoryInfoService = {
    .type = HOMEKIT_SERVICE_ACCESSORY_INFORMATION,
    .primary = false,
    .characteristics = (homekit_characteristic_t*[]){
        &nameChar,
        &manufacturerChar,
        &serialNumberChar,
        &modelChar,
        &firmwareChar,
        &identifyChar,
        NULL
    }
};
