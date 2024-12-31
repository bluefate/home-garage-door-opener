#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <arduino_homekit_server.h>
#include <homekit/homekit.h>
#include <homekit/characteristics.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// ------------- WIFI -------------
#define WIFI_SSID       "your-wifi-name"
#define WIFI_PASSWORD   "your-wifi-password"

// ------------- HomeKit -------------
// HomeKit pairing code, e.g. 202-02-202
char accessory_password[] = "202-02-202";

// Apple says for garage doors:
//   CurrentDoorState: 0=OPEN, 1=CLOSED, 2=OPENING, 3=CLOSING, 4=STOPPED
//   TargetDoorState:  0=OPEN, 1=CLOSED ???
//   ObstructionDetected: bool
//   DoorSensorState: 0=OPEN, 1=CLOSED

// ------------- Globals -------------
bool systemReady = false;
bool blinkState = false;
int lastvalue = 0;
unsigned long lastBlink = 0;
unsigned long lastCheck = 0;

// We'll track if the door is moving due to a HomeKit command
bool doorMoving = false;
unsigned long doorMoveStart = 0;  // timestamp when door started opening/closing

// ------------- Pins -------------
#define PIN_BLUE_LED      LED_BUILTIN
#define PIN_GREEN_LED     D1
#define PIN_RED_LED       D2
#define PIN_REED_SENSOR   D5   // Magnetic door sensor
#define PIN_RELAY         D6

// ----- Forward declarations -----
//x//void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context);
void targetDoorStateCallback(homekit_characteristic_t* ch, homekit_value_t value, void* context);
void identifyAccessory(homekit_characteristic_t* ch, homekit_value_t value, void* context);

// ================================
// DOOR CHARACTERISTICS
// ================================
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
  .permissions = (homekit_permissions_t)(
      homekit_permissions_paired_read |
      homekit_permissions_notify
  ),
  .value = HOMEKIT_UINT8(1)  // default to CLOSED
};

homekit_characteristic_t targetDoorState = {
  .type = HOMEKIT_CHARACTERISTIC_TARGET_DOOR_STATE,
  .description = (char*)"TargetDoorState",
  .format = homekit_format_uint8,
  .permissions = (homekit_permissions_t)(
      homekit_permissions_paired_read |
      homekit_permissions_paired_write |
      homekit_permissions_notify
  ),
  .value = HOMEKIT_UINT8(1), // default to CLOSED
  .callback = &targetDoorStateChange
};

homekit_characteristic_t obstructionDetected = {
  .type = HOMEKIT_CHARACTERISTIC_OBSTRUCTION_DETECTED,
  .description = (char*)"Obstruction",
  .format = homekit_format_bool,
  .permissions = (homekit_permissions_t)(
      homekit_permissions_paired_read |
      homekit_permissions_notify
  ),
  .value = HOMEKIT_BOOL(false)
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

//x//homekit_service_t switchService = {
//x//    .type = HOMEKIT_SERVICE_SWITCH,
//x//    .primary = true,
//x//    .characteristics = (homekit_characteristic_t*[]){
//x//        &switch_on,
//x//        NULL
//x//    }
//x//};

homekit_service_t garageDoorService = {
    .type = HOMEKIT_SERVICE_GARAGE_DOOR_OPENER,
    .primary = true,
    .characteristics = (homekit_characteristic_t*[]){
        &currentDoorState,
        &targetDoorState,
        &obstructionDetected,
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
        //x//&switchService,
        &garageDoorService,
        &contactSensorService, // <-- Add the contact sensor service
        NULL
    }
};

// ------------- Helper: Read door sensor (HIGH=CLOSED, LOW=OPEN) -------------
uint8_t readDoorSensor() {
  int sensorState = digitalRead(PIN_REED_SENSOR);
  // HomeKit contact sensor uses:
  // DoorSensorState:  0=OPEN, 1=CLOSED
  //return (sensorState == HIGH) ? 1 : 0;
  return (sensorState == HIGH) ? 0 : 1;
}


// ================================
// HOMEKIT SERVER CONFIG
// ================================
homekit_accessory_t* accessories[] = {
    &accessory,
    NULL
};

homekit_server_config_t config = {
    .accessories = accessories,
    .password = accessory_password
};

// ================================
// CALLBACK IMPLEMENTATIONS
// ================================
//x//void on_switch_on(homekit_characteristic_t* ch, homekit_value_t value, void* context) {
//x//    bool is_on = value.bool_value;
//x//    Serial.print("[HomeKit] Switch set to: ");
//x//    Serial.println(is_on ? "ON" : "OFF");
//x//
//x//    if (is_on) {
//x//        // Relay ON, Red LED ON
//x//        digitalWrite(PIN_RELAY, HIGH);
//x//        digitalWrite(PIN_RED_LED, HIGH);
//x//
//x//        // Keep relay on for ~1 second
//x//        delay(1100);
//x//
//x//        // Relay OFF, Red LED OFF
//x//        digitalWrite(PIN_RELAY, LOW);
//x//        digitalWrite(PIN_RED_LED, LOW);
//x//
//x//        // Reset switch to OFF
//x//        switch_on.value.bool_value = false;
//x//        homekit_characteristic_notify(&switch_on, switch_on.value);
//x//    }
//x//}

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
    Serial.println(requestedState == 0 ? "OPEN" : "CLOSED");

    // (1) Relay ON only when user explicitly taps open/close
    // Relay ON, Red LED ON
    digitalWrite(PIN_RELAY, HIGH);
    digitalWrite(PIN_RED_LED, HIGH);
    delay(1100);
    // Relay OFF, Red LED OFF
    digitalWrite(PIN_RELAY, LOW);
    digitalWrite(PIN_RED_LED, LOW);

    // (2) Mark door as moving
    doorMoving = true;
    doorMoveStart = millis();

    // If request is open(0), set currentDoorState to OPENING(2)
    // If request is close(1), set currentDoorState to CLOSING(3)
    currentDoorState.value.int_value = (requestedState == 0) ? 2 : 3;
    homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
  
    // Mark the door as "OPENING" or "CLOSING" for a short time
    //if (requestedState == 0) {
    //    currentDoorState.value.int_value = 2; // 2=OPENING
    //} else {
    //    currentDoorState.value.int_value = 3; // 3=CLOSING
    //}
    //homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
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


    // Initialize door states based on sensor
    // If sensor=HIGH => door closed => TDS=1, CDS=1
    // If sensor=LOW  => door open   => TDS=0, CDS=0
    if (readDoorSensor() == 1) {
      Serial.println("[Door] is CLOSED");
      currentDoorState.value.int_value = 1; // closed
      targetDoorState.value.int_value = 1;  // closed
    } else {
      Serial.println("[Door] is OPEN");
      currentDoorState.value.int_value = 0; // open
      targetDoorState.value.int_value = 0;  // open
    }
    
    
    // Start HomeKit server
    arduino_homekit_setup(&config);
    Serial.println("[HomeKit] Server started.");
   
    systemReady = true;
    digitalWrite(PIN_GREEN_LED, LOW);
    digitalWrite(PIN_RED_LED,   LOW);
    digitalWrite(PIN_BLUE_LED,  LOW);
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

    uint8_t sensorVal = readDoorSensor();

    if (doorSensorState.value.int_value != sensorVal) {
        doorSensorState.value.int_value = sensorVal;
        Serial.println("============================================");
        Serial.println("sensorVal: " + String(sensorVal)) ;
        Serial.println("============================================");
   //     homekit_characteristic_notify(&doorSensorState, doorSensorState.value);
   //     
   //     if (sensorVal == 1) {
   //         Serial.println("[Door] is CLOSED (Contact Detected)");
   //         digitalWrite(PIN_GREEN_LED, LOW);
   //         currentDoorState.value.int_value = 1;
   //         homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
   //    } else {
   //         Serial.println("[Door] is OPEN (Contact Not Detected)");
   //         digitalWrite(PIN_GREEN_LED, HIGH);
   //         currentDoorState.value.int_value = 0;
   //         homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
   //     }
    }

    if (lastvalue != currentDoorState.value.int_value) {
        lastvalue = currentDoorState.value.int_value;
        Serial.println("============================================");
        Serial.println("lastvalue: " + String(lastvalue)) ;
        Serial.println("============================================");
    }
    

    if (millis() - lastCheck > 2000) {
      lastCheck = millis();


      
      // If door is "opening" (2) but sensor says closed -> keep waiting
      // If sensor says open => set CDS=0
      if (currentDoorState.value.int_value == 2) {
          // opening
          Serial.println("[Door] opening");
          if (sensorVal == 0) {
              // now open
              currentDoorState.value.int_value = 0;
              homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
              targetDoorState.value.int_value = 0;
              homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
              Serial.println("[Door] Now OPEN");
          }
      }
      // If door is "closing" (3) but sensor says open -> keep waiting
      // If sensor says closed => set CDS=1
      else if (currentDoorState.value.int_value == 3) {
          // closing
          Serial.println("[Door] closing");
          if (sensorVal == 1) {
              // now closed
              currentDoorState.value.int_value = 1;
              homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
              targetDoorState.value.int_value = 1;
              homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
              Serial.println("[Door] Now CLOSED");
          }
      }
      // If door is open(0) or closed(1), check if sensor changed
      else if (0 == 1) {
          // If CDS=1 (closed) but sensor says open => mismatch
          // That might happen if door was manually moved
          if ((currentDoorState.value.int_value == 1) && (sensorVal == 0)) {
              currentDoorState.value.int_value = 0;
              homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
              targetDoorState.value.int_value = 0;
              homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
              Serial.println("[Door] Manually changed to OPEN");
          }
          // If CDS=0 (open) but sensor says closed => mismatch
          else if ((currentDoorState.value.int_value == 0) && (sensorVal == 1)) {
              currentDoorState.value.int_value = 1;
              homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
              targetDoorState.value.int_value = 1;
              homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
              Serial.println("[Door] Manually changed to CLOSED");
          }
      }

  }
}
