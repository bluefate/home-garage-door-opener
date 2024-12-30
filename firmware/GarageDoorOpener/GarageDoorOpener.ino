#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// ----- Wi-Fi Info -----
#define WIFI_SSID       "your-wifi-name"
#define WIFI_PASSWORD   "your-wifi-password"

// HomeKit pairing code, e.g. 202-02-202
char accessory_password[] = "202-02-202";

// System flags and timing
bool systemReady = false;
bool blinkState = false;
unsigned long lastBlink = 0;

// ----- Pin Definitions -----
#define PIN_BLUE_LED      LED_BUILTIN
#define PIN_GREEN_LED     D1
#define PIN_RED_LED       D2
#define PIN_REED_SENSOR   D5   // Magnetic door sensor
#define PIN_RELAY         D6

// Forward declarations
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context);
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context);

// ================================
// SWITCH CHARACTERISTIC
// ================================
homekit_characteristic_change_callback_t on_switch_callback = { 
  .function = on_switch_on 
};

homekit_characteristic_t switch_on = {
    .type = HOMEKIT_CHARACTERISTIC_ON,
    .description = (char*)"GarageDoorSwitch",
    .format = homekit_format_bool,
    .permissions = (homekit_permissions_t)(
        homekit_permissions_paired_read |
        homekit_permissions_paired_write |
        homekit_permissions_notify
    ),
    .value = HOMEKIT_BOOL(false),
    .callback = &on_switch_callback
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
    .value = HOMEKIT_STRING((char*)"NodeMCU")
};

homekit_characteristic_t firmwareChar = {
    .type = HOMEKIT_CHARACTERISTIC_FIRMWARE_REVISION,
    .description = (char*)"Firmware",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"0.1")
};

// ================
// IDENTIFY
// ================
homekit_characteristic_change_callback_t identify_callback = { 
  .function = identifyAccessory 
};

homekit_characteristic_t identifyChar = {
    .type = HOMEKIT_CHARACTERISTIC_IDENTIFY,
    .description = (char*)"Identify",
    .format = homekit_format_bool,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_write),
    .value = HOMEKIT_BOOL(false),
    .callback = &identify_callback
};

// ================================
// CONTACT SENSOR CHARACTERISTIC
// ================================
// Apple defines CONTACT_SENSOR_STATE as:
//   0 = CONTACT_NOT_DETECTED (Door OPEN)
//   1 = CONTACT_DETECTED     (Door CLOSED)
homekit_characteristic_t doorSensorState = {
    .type = HOMEKIT_CHARACTERISTIC_CONTACT_SENSOR_STATE, // 0x6A
    .description = (char*)"Door Sensor",
    .format = homekit_format_uint8,
    .permissions = (homekit_permissions_t)(
        homekit_permissions_paired_read |
        homekit_permissions_notify
    ),
    .value = HOMEKIT_UINT8(0) // default to "open"
};

// SERVICE for the Contact Sensor
homekit_service_t contactSensorService = {
    .type = HOMEKIT_SERVICE_CONTACT_SENSOR,  // 0x80
    .primary = false,
    .characteristics = (homekit_characteristic_t*[]){
        &doorSensorState,
        NULL
    }
};

// ================================
// SERVICES DEFINITION
// ================================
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

homekit_service_t switchService = {
    .type = HOMEKIT_SERVICE_SWITCH,
    .primary = true,
    .characteristics = (homekit_characteristic_t*[]){
        &switch_on,
        NULL
    }
};

// ================================
// ACCESSORY + ACCESSORY LIST
// ================================
homekit_accessory_t accessory = {
    .id = 1,
    .category = homekit_accessory_category_switch,
    .services = (homekit_service_t*[]){
        &accessoryInfoService,
        &switchService,
        &contactSensorService, // <-- Add the contact sensor service
        NULL
    }
};

homekit_accessory_t* accessories[] = {
    &accessory,
    NULL
};

// ================================
// HOMEKIT SERVER CONFIG
// ================================
homekit_server_config_t config = {
    .accessories = accessories,
    .password = accessory_password
};

// ================================
// CALLBACK IMPLEMENTATIONS
// ================================
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    bool is_on = value.bool_value;
    Serial.print("[HomeKit] Switch set to: ");
    Serial.println(is_on ? "ON" : "OFF");

    if (is_on) {
        // Relay ON, Red LED ON
        digitalWrite(PIN_RELAY, HIGH);
        //digitalWrite(PIN_GREEN_LED, HIGH);
        digitalWrite(PIN_RED_LED, HIGH);

        // Keep relay on for ~1 second
        delay(1100);

        // Relay OFF, Red LED OFF
        digitalWrite(PIN_RELAY, LOW);
        //digitalWrite(PIN_GREEN_LED, LOW);
        digitalWrite(PIN_RED_LED, LOW);

        // Reset switch to OFF
        switch_on.value.bool_value = false;
        homekit_characteristic_notify(&switch_on, switch_on.value);
    }
}

// ------------- Identify -------------
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    Serial.println("[HomeKit] Identify requested");
    // Blink RED LED 3 times
    for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_RED_LED, HIGH);
        delay(300);
        digitalWrite(PIN_RED_LED, LOW);
        delay(300);
    }
}

// ================================
// SETUP & LOOP
// ================================

// ------------- setup -------------
void setup() {
    Serial.begin(115200);
    Serial.println("\n[Setup] Starting...");

    pinMode(PIN_BLUE_LED,       OUTPUT);
    pinMode(PIN_GREEN_LED,      OUTPUT);
    pinMode(PIN_RED_LED,        OUTPUT);
    //pinMode(PIN_REED_SENSOR,  INPUT);
    pinMode(PIN_REED_SENSOR,    INPUT_PULLUP); // enable the internal pull-up resistor instead of using 10kΩ
    pinMode(PIN_RELAY,          OUTPUT);

    digitalWrite(PIN_GREEN_LED, HIGH);
    digitalWrite(PIN_RED_LED,   HIGH);
    digitalWrite(PIN_BLUE_LED,  HIGH);
    digitalWrite(PIN_RELAY,     LOW);

    // Connect to Wi-Fi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("[WiFi] Connecting...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(400);
        Serial.print(".");
        digitalWrite(PIN_RED_LED, HIGH);
        delay(200); 
        digitalWrite(PIN_BLUE_LED, LOW);
        
    }
    Serial.println("\n[WiFi] Connected!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());

    // ----- OTA Setup -----
    ArduinoOTA.setHostname("My Garage Door"); // Optional
    //ArduinoOTA.setPassword("your-ota-password");         // Optional
    ArduinoOTA.setPassword(accessory_password);
    
    ArduinoOTA.onStart([]() {
      Serial.println("[OTA] Start updating...");
    });
    ArduinoOTA.onEnd([]() {
      Serial.println("[OTA] Done!");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("[OTA] Progress: %u%%\r", (progress * 100) / total);
    });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.printf("[OTA] Error[%u]: ", error);
    });
    
    ArduinoOTA.begin();
    Serial.println("[OTA] Ready for updates.");
    
    // Start HomeKit server
    arduino_homekit_setup(&config);
    Serial.println("[HomeKit] Server started.");
   
    systemReady = true;
    digitalWrite(PIN_GREEN_LED, LOW);
    digitalWrite(PIN_RED_LED,   LOW);
    digitalWrite(PIN_BLUE_LED,  LOWGH);
}

// ------------- Loop -------------
void loop() {
    arduino_homekit_loop();
    ArduinoOTA.handle();

    // Blink green LED every 2.5 seconds (if system ready)
    if (systemReady) {
        if (millis() - lastBlink >= 3000) {
            lastBlink = millis();
            blinkState = !blinkState;
            //digitalWrite(PIN_GREEN_LED, blinkState ? HIGH : LOW);
            digitalWrite(PIN_BLUE_LED, LOW);
            delay(100); 
            digitalWrite(PIN_BLUE_LED, HIGH);
        }
    }

    // Check door sensor
    int sensorState = digitalRead(PIN_REED_SENSOR);
    // HomeKit contact sensor uses:
    // 1 = OPEN
    // 0 = CLOSED
    uint8_t newVal = sensorState == HIGH ? 1 : 0;
    if (doorSensorState.value.int_value != newVal) {
        doorSensorState.value.int_value = newVal;
        homekit_characteristic_notify(&doorSensorState, doorSensorState.value);
        
        if (newVal == 0) {
            Serial.println("Door is CLOSED (Contact Detected)");
            digitalWrite(PIN_GREEN_LED, LOW);
        } else {
            Serial.println("Door is OPEN (Contact Not Detected)");
            digitalWrite(PIN_GREEN_LED, HIGH);
        }
    }
}
