#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>

// --------------------
// Wi-Fi credentials
// --------------------
#define WIFI_SSID       "your-wifi-name"
#define WIFI_PASSWORD   "your-wifi-password"

// Adjust your desired HomeKit password
char homekit_password[] = "101-01-101";

// ESP8266 pin definitions
#define PIN_GREEN_LED D1
#define PIN_RED_LED   D2
#define PIN_RELAY     D6

// Forward declarations
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context);
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context);

// ----------------------------
// HomeKit Characteristic Setup
// ----------------------------
homekit_characteristic_t switch_on = HOMEKIT_CHARACTERISTIC_(
    ON, false,
    .callback=HOMEKIT_CHARACTERISTIC_CALLBACK(on_switch_on)
);

// Accessory info characteristics (define them separately, then reference them)
homekit_characteristic_t nameChar =
    HOMEKIT_CHARACTERISTIC_(NAME, "Garage Door");
homekit_characteristic_t manufacturerChar =
    HOMEKIT_CHARACTERISTIC_(MANUFACTURER, "DIY");
homekit_characteristic_t serialNumberChar =
    HOMEKIT_CHARACTERISTIC_(SERIAL_NUMBER, "001");
homekit_characteristic_t modelChar =
    HOMEKIT_CHARACTERISTIC_(MODEL, "NodeMCU");
homekit_characteristic_t firmwareChar =
    HOMEKIT_CHARACTERISTIC_(FIRMWARE_REVISION, "0.1");
homekit_characteristic_t identifyChar =
    HOMEKIT_CHARACTERISTIC_(IDENTIFY, identifyAccessory);

// -------------------------
// HomeKit Accessory & Server
// -------------------------
homekit_accessory_t* accessories[] = {
    HOMEKIT_ACCESSORY(
        .id = 1,
        .category = homekit_accessory_category_switch, // We'll treat it as a "Switch"
        .services = (homekit_service_t*[]){
            // Accessory Information Service
            HOMEKIT_SERVICE(
                ACCESSORY_INFORMATION,
                .characteristics = (homekit_characteristic_t*[]){
                    &nameChar,
                    &manufacturerChar,
                    &serialNumberChar,
                    &modelChar,
                    &firmwareChar,
                    &identifyChar,
                    NULL
                }
            ),
            // Actual "Switch" Service
            HOMEKIT_SERVICE(
                SWITCH,
                .primary = true,
                .characteristics = (homekit_characteristic_t*[]){
                    &switch_on,
                    NULL
                }
            ),
            NULL
        }
    ),
    NULL
};

homekit_server_config_t config = {
    .accessories = accessories,
    .password = homekit_password
};

// ---------------------------
// Callback Implementations
// ---------------------------
void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    bool is_on = value.bool_value;
    Serial.print("[HomeKit] Switch set to: ");
    Serial.println(is_on);

    if (is_on) {
        // Turn relay ON
        digitalWrite(PIN_RELAY, HIGH);

        // Optional LED feedback
        digitalWrite(PIN_GREEN_LED, HIGH);
        digitalWrite(PIN_RED_LED, LOW);

        delay(2000); // 2 seconds

        // Turn relay OFF
        digitalWrite(PIN_RELAY, LOW);
        digitalWrite(PIN_GREEN_LED, LOW);
        digitalWrite(PIN_RED_LED, LOW);

        // Reset switch to off in Home app (since it's momentary)
        switch_on.value.bool_value = false;
        homekit_characteristic_notify(&switch_on, switch_on.value);
    }
}

void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
    Serial.println("[HomeKit] Identify requested");
    // Simple blink on red LED
    for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_RED_LED, HIGH);
        delay(300);
        digitalWrite(PIN_RED_LED, LOW);
        delay(300);
    }
}

// ----------------
// Standard Setup/Loop
// ----------------
void setup() {
    Serial.begin(115200);
    Serial.println("\n[Setup] Starting...");

    pinMode(PIN_GREEN_LED, OUTPUT);
    pinMode(PIN_RED_LED,   OUTPUT);
    pinMode(PIN_RELAY,     OUTPUT);

    digitalWrite(PIN_GREEN_LED, LOW);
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

    // Start HomeKit server
    arduino_homekit_setup(&config);
    Serial.println("[HomeKit] Server started.");
}

void loop() {
    arduino_homekit_loop();
    // Insert any other tasks here
}
