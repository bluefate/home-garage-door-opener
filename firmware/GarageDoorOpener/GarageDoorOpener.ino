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

// Pairing code: e.g. 101-01-101
char accessory_password[] = "101-01-101";

bool systemReady = false;
bool blinkState = false;
unsigned long lastBlink = 0;


// ----- Pin Definitions -----
#define PIN_GREEN_LED   D1
#define PIN_RED_LED     D2
#define PIN_SENSOR      D3
#define PIN_RELAY       D6

// Forward declarations
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context);
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context);

// ================================
//       SWITCH CHARACTERISTIC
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
//   ACCESSORY INFO CHARACTERISTICS
// ================================
homekit_characteristic_t nameChar = {
    .type = HOMEKIT_CHARACTERISTIC_NAME,
    .description = (char*)"Name",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"Garage Door")
};

homekit_characteristic_t manufacturerChar = {
    .type = HOMEKIT_CHARACTERISTIC_MANUFACTURER,
    .description = (char*)"Manufacturer",
    .format = homekit_format_string,
    .permissions = (homekit_permissions_t)(homekit_permissions_paired_read),
    .value = HOMEKIT_STRING((char*)"DIY")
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
//      SERVICES DEFINITION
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
//    ACCESSORY + ACCESSORY LIST
// ================================
homekit_accessory_t accessory = {
    .id = 1,
    .category = homekit_accessory_category_switch,
    .services = (homekit_service_t*[]){
        &accessoryInfoService,
        &switchService,
        NULL
    }
};

homekit_accessory_t* accessories[] = {
    &accessory,
    NULL
};

// ================================
//   HOMEKIT SERVER CONFIG
// ================================
homekit_server_config_t config = {
    .accessories = accessories,
    .password = accessory_password
};

// ================================
//    CALLBACK IMPLEMENTATIONS
// ================================
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    bool is_on = value.bool_value;
    Serial.print("[HomeKit] Switch set to: ");
    Serial.println(is_on ? "ON" : "OFF");

    if (is_on) {
        // Relay ON, Green LED ON, Red LED OFF
        digitalWrite(PIN_RELAY, HIGH);
        //digitalWrite(PIN_GREEN_LED, HIGH);
        digitalWrite(PIN_RED_LED, HIGH);

        // time for relay
        delay(1100);

        // Relay OFF, all LEDs OFF
        digitalWrite(PIN_RELAY, LOW);
        //digitalWrite(PIN_GREEN_LED, LOW);
        digitalWrite(PIN_RED_LED, LOW);

        // Reset switch to OFF
        switch_on.value.bool_value = false;
        homekit_characteristic_notify(&switch_on, switch_on.value);
    }
}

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
//      SETUP & LOOP
// ================================
void setup() {
    Serial.begin(115200);
    Serial.println("\n[Setup] Starting...");

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(PIN_GREEN_LED, OUTPUT);
    pinMode(PIN_RED_LED,   OUTPUT);
    pinMode(PIN_SENSOR,    INPUT);
    pinMode(PIN_RELAY,     OUTPUT);

    digitalWrite(PIN_GREEN_LED, HIGH);
    digitalWrite(PIN_RED_LED,   LOW);
    digitalWrite(PIN_RELAY,     LOW);

    // Connect to Wi-Fi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("[WiFi] Connecting...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\n[WiFi] Connected!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());

    // ----- OTA Setup -----
    ArduinoOTA.setHostname("MyGarageDoor"); // Optional
    ArduinoOTA.setPassword("your-ota-password");        // Optional
    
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
    
    // Begin OTA
    ArduinoOTA.begin();
    Serial.println("[OTA] Ready for updates.");
    

    // Start HomeKit server
    arduino_homekit_setup(&config);
    Serial.println("[HomeKit] Server started.");
    systemReady = true;
}

void loop() {
    arduino_homekit_loop();
    ArduinoOTA.handle();

    // Door sensor check
    int sensorState = digitalRead(PIN_SENSOR);
    if (sensorState == HIGH) {
        Serial.println("Door is CLOSED");
        digitalWrite(LED_BUILTIN, LOW);
        delay(500);
    } else {
        Serial.println("Door is OPEN");
        digitalWrite(LED_BUILTIN, HIGH);
        delay(500);
    }


    
    // Add any additional logic if needed

    if (systemReady) {
        // Blink green LED every 10 seconds
        if (millis() - lastBlink >= 2500) {
            lastBlink = millis();
            blinkState = !blinkState;
            digitalWrite(PIN_GREEN_LED, blinkState ? HIGH : LOW);
            //digitalWrite(PIN_GREEN_LED, HIGH);
            //delay(500);
            //digitalWrite(PIN_GREEN_LED, LOW);
        }
    }

    
}
