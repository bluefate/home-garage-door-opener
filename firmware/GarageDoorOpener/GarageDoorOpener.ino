#include <Arduino.h>
#include <ESP8266WiFi.h>

// HomeKit libraries from Mixiaoxiao's Arduino-HomeKit-ESP8266
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>

// --------------------
// Adjust these as needed
// --------------------
#define WIFI_SSID       "your-wifi-name"
#define WIFI_PASSWORD   "your-wifi-password"

// HomeKit pairing code format: "XXX-XX-XXX"
#define HOMEKIT_PASS    "101-01-101"

// ESP8266 pin definitions
#define PIN_GREEN_LED D1
#define PIN_RED_LED   D2
#define PIN_RELAY     D6

// Forward declarations for HomeKit callbacks
void on_switch_on(const homekit_value_t value);
void identify(homekit_value_t _value);

// Create a HomeKit characteristic to represent our door control (a simple "Switch" for now)
homekit_characteristic_t switch_on = HOMEKIT_CHARACTERISTIC_(
    ON, false,
    .callback=HOMEKIT_CHARACTERISTIC_CALLBACK(on_switch_on)
);

// Accessory information and service
homekit_accessory_t *accessories[] = {
    HOMEKIT_ACCESSORY(
        .id=1,
        .category=homekit_accessory_category_switch, // "Switch" category
        .services=(homekit_service_t*[]){
            HOMEKIT_SERVICE(
                ACCESSORY_INFORMATION,
                .characteristics=(homekit_characteristic_t*[]){
                    HOMEKIT_CHARACTERISTIC(NAME, "Garage Door"),
                    HOMEKIT_CHARACTERISTIC(MANUFACTURER, "DIY"),
                    HOMEKIT_CHARACTERISTIC(SERIAL_NUMBER, "001"),
                    HOMEKIT_CHARACTERISTIC(MODEL, "NodeMCU"),
                    HOMEKIT_CHARACTERISTIC(FIRMWARE_REVISION, "0.1"),
                    HOMEKIT_CHARACTERISTIC(IDENTIFY, identify),
                    NULL
                }
            ),
            HOMEKIT_SERVICE(
                SWITCH, // we’ll treat the door like a switch for simplicity
                .primary=true,
                .characteristics=(homekit_characteristic_t*[]){
                    &switch_on,
                    NULL
                }
            ),
            NULL
        }
    ),
    NULL
};

// HomeKit server configuration
homekit_server_config_t config = {
    .accessories = accessories,
    .password = HOMEKIT_PASS
};

// Callback when Home app toggles the “switch”
void on_switch_on(const homekit_value_t value) {
    bool is_on = value.bool_value;
    Serial.print("[HomeKit] Switch set to: ");
    Serial.println(is_on);

    if (is_on) {
        // Turn on relay for 2 seconds
        digitalWrite(PIN_RELAY, HIGH);

        // Optional: Indicate relay activity on LEDs if you like
        digitalWrite(PIN_GREEN_LED, HIGH);
        digitalWrite(PIN_RED_LED, LOW);

        delay(2000);

        // Turn relay off, revert LEDs
        digitalWrite(PIN_RELAY, LOW);
        digitalWrite(PIN_GREEN_LED, LOW);
        digitalWrite(PIN_RED_LED, LOW);

        // Reset switch to off in Home app (because we don't really track door state)
        switch_on.value.bool_value = false;
        homekit_characteristic_notify(&switch_on, switch_on.value);
    }
}

// Identify callback - used by HomeKit if you press “Identify” in the Home app
void identify(homekit_value_t _value) {
    Serial.println("[HomeKit] Identify requested");
    // You could blink the LED here if you want
    for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_RED_LED, HIGH);
        delay(300);
        digitalWrite(PIN_RED_LED, LOW);
        delay(300);
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n[Setup] Starting...");

    pinMode(PIN_GREEN_LED, OUTPUT);
    pinMode(PIN_RED_LED, OUTPUT);
    pinMode(PIN_RELAY, OUTPUT);

    digitalWrite(PIN_GREEN_LED, LOW);
    digitalWrite(PIN_RED_LED, LOW);
    digitalWrite(PIN_RELAY, LOW);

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
    // HomeKit server needs to be continuously polled
    arduino_homekit_loop();

    // Keep everything else minimal here.
    // Additional logic or sensor reading can go here if needed.
}
