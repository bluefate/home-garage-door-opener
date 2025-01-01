#include <Arduino.h>
#include "LEDControl.h"
#include "Control.h"
#include "WiFiFunctions.h"
#include "OTAUpdate.h"
#include "GarageDoor.h"


// ------------- WIFI -------------
const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASSWORD = "your-wifi-password";

// Optional OTA hostname and password
const char* otaHostname = "My Garage Door";
const char* otaPassword = "303-03-303";


// ------------- HomeKit -------------
// HomeKit pairing code, e.g. 303-03-303
char pairing_Code[] = "303-03-303";

// Apple says for garage doors:
//   CurrentDoorState: 0=OPEN, 1=CLOSED, 2=OPENING, 3=CLOSING, 4=STOPPED
//   TargetDoorState:  0=OPEN, 1=CLOSED ???
//   ObstructionDetected: bool
//   DoorSensorState: 0=OPEN, 1=CLOSED



// ------------- Globals -------------
bool systemReady = false;
//n//bool blinkState = false;
//n//int lastvalue = 0;
//n//unsigned long lastBlink = 0;
//n//unsigned long lastCheck = 0;

// We'll track if the door is moving due to a HomeKit command
//n//bool doorMoving = false;
//n//unsigned long doorMoveStart = 0;  // timestamp when door started opening/closing
















// ================================
// CONTACT SENSOR CHARACTERISTIC
// ================================
// Apple defines CONTACT_SENSOR_STATE as:
//   0 = CONTACT_NOT_DETECTED (Door OPEN)
//   1 = CONTACT_DETECTED     (Door CLOSED)
//n//homekit_characteristic_t doorSensorState = {
//n//    .type = HOMEKIT_CHARACTERISTIC_CONTACT_SENSOR_STATE, // 0x6A
//n//.description = (char*)"Door Sensor",
//n//.format = homekit_format_uint8,
//n//.permissions = (homekit_permissions_t)(
//n//homekit_permissions_paired_read |
//n//homekit_permissions_notify
//n//),
//n//.value = HOMEKIT_UINT8(0) // default to "open"
//n//};

// SERVICE for the Contact Sensor
//n//homekit_service_t contactSensorService = {
//n//.type = HOMEKIT_SERVICE_CONTACT_SENSOR,  // 0x80
//n//.primary = false,
//n//.characteristics = (homekit_characteristic_t*[]){
//n//&doorSensorState,
//n//NULL
//n//}
//n//};

// ================================
// SERVICES DEFINITION
// ================================
//n//homekit_service_t accessoryInfoService = {
//n//.type = HOMEKIT_SERVICE_ACCESSORY_INFORMATION,
//n//.primary = false,
//n//.characteristics = (homekit_characteristic_t*[]){
//n//&nameChar,
//n//&manufacturerChar,
//n//&serialNumberChar,
//n//&modelChar,
//n//&firmwareChar,
//n//&identifyChar,
//n//NULL
//n//}
//n//};

//x//homekit_service_t switchService = {
//x//    .type = HOMEKIT_SERVICE_SWITCH,
//x//    .primary = true,
//x//    .characteristics = (homekit_characteristic_t*[]){
//x//        &switch_on,
//x//        NULL
//x//    }
//x//};

//n//homekit_service_t garageDoorService = {
//n//.type = HOMEKIT_SERVICE_GARAGE_DOOR_OPENER,
//n//.primary = true,
//n//.characteristics = (homekit_characteristic_t*[]){
//n//&currentDoorState,
//n//&targetDoorState,
//n//&obstructionDetected,
//n//NULL
//n//}
//n//};

// ================================
// ACCESSORY + ACCESSORY LIST
// ================================
//n//// .category = homekit_accessory_category_switch,
//n//homekit_accessory_t accessory = {
//n//.id = 1,
//n//.category = homekit_accessory_category_garage,
//n//.services = (homekit_service_t*[]){
//n//&accessoryInfoService,
//n//&garageDoorService,
//n////x//&switchService,
//n//&contactSensorService, // <-- Add the contact sensor service
//n//NULL
//n//}
//n//};

// Helper to read the sensor (HIGH=closed, LOW=open)
//n//static inline bool isDoorClosed() {
//n//return (digitalRead(PIN_REED_SENSOR) == HIGH);
//n//}
//n//static void updateCurrentDoorState(int new_state) {
//0 = Open
//1 = Closed
//2 = Opening
//3 = Closing
//4 = Stopped (optional)
//n//currentDoorState.value = HOMEKIT_UINT8(new_state);
//n//homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//n//}
//n//static int getCurrentDoorState() {
//n//return currentDoorState.value.int_value;
//n//}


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








// ================================
// SETUP & LOOP
// ================================

// ------------- setup -------------
void setup() {
  Serial.begin(115200);
  Serial.println("\n[Setup] Starting...");

  // Initialize LEDs
  setupLEDs();

  // Initialize Control
  setupControl();

  // Initialize Wi-Fi
  setupWiFi(WIFI_SSID, WIFI_PASSWORD);

  // Initialize OTA
  setupOTA(otaHostname, otaPassword);


  // Setup HomeKit for the garage door
  setupGarageDoor(pairing_Code);







  systemReady = true;
  turnOffLED(BLUE);
  turnOffLED(GREEN);
  turnOffLED(RED);
  Serial.println("\n[Setup] Setup complete");
  flashLED(BLUE);
}

// ------------- Loop -------------
void loop() {

  // test
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');

    if (command == "test") {
      Serial.println("[TEST] Running Test on LEDs");
      flashLED(BLUE);
      flashLED(RED);
      flashLED(GREEN);
    }
  }

  // handleControl();
  handleRelay();

  handleOTA();
  handleGarageDoor();
}




//n//   //pinMode(PIN_REED_SENSOR,  INPUT);
//n//   pinMode(PIN_REED_SENSOR,    INPUT_PULLUP); // enable the internal pull-up resistor instead of using 10kΩ
//n//  pinMode(PIN_RELAY,          OUTPUT);


//n//  digitalWrite(PIN_RELAY,     LOW);


// Initialize door states based on sensor
// If sensor=HIGH => door closed => TDS=1, CDS=1
// If sensor=LOW  => door open   => TDS=0, CDS=0
//if (readDoorSensor() == 1) {

//n// if (isDoorClosed()) {
//n//   // sensor = HIGH => closed
//n//   Serial.println("[Door] is CLOSED");
//n//      currentDoorState.value.int_value = 1; // closed
//n//targetDoorState.value.int_value = 1;  // closed
//n//} else {
//n//// sensor = LOW => closed
//n//Serial.println("[Door] is OPEN");
//n//currentDoorState.value.int_value = 0; // open
//n//targetDoorState.value.int_value = 0;  // open
//n//}



//    arduino_homekit_loop();
// Blink green LED every 2.5 seconds (if system ready)
//n//   if (systemReady) {
//n//      if (millis() - lastBlink >= 3000) {
//n//          lastBlink = millis();
//n//          blinkState = !blinkState;
//n//          //digitalWrite(PIN_GREEN_LED, blinkState ? HIGH : LOW);
//n//          turnOnLED(LED_BLUE);
//n//          delay(100);
//n//          turnOffLED(LED_BLUE);
//n//      }
//n//  }

//uint8_t sensorVal = readDoorSensor();

//if (doorSensorState.value.int_value != sensorVal) {
//    doorSensorState.value.int_value = sensorVal;
//    Serial.println("============================================");
//    Serial.println("sensorVal: " + String(sensorVal)) ;
//    Serial.println("============================================");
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
// }

//if (lastvalue != currentDoorState.value.int_value) {
//    lastvalue = currentDoorState.value.int_value;
//    Serial.println("============================================");
//    Serial.println("lastvalue: " + String(lastvalue)) ;
//    Serial.println("============================================");
// }


// (3) If door is moved manually, do not trigger relay.
//     Instead, we detect sensor changes and update states accordingly.
//n//if (millis() - lastCheck > 2000) {
//n//lastCheck = millis();

//n// bool closed = isDoorClosed(); // true=closed, false=open

//n//
//n//// if door not moving, but sensor changed => manual action
//n//if (!doorMoving) {
//n//// if currentDoorState=1 (CLOSED) but sensor says open => door manually opened
//n////n//// if currentDoorState=0 (OPEN) but sensor says closed => door manually closed
//n//uint8_t cds = currentDoorState.value.int_value;
//n//
//n//if (cds == 1 && !closed) { // was closed, now open
//n////n//currentDoorState.value.int_value = 0; // OPEN
//n//targetDoorState.value.int_value = 0;  // OPEN
//n//homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//n//homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
//n//Serial.println("[Door] Manually changed to OPEN");
//n//
//n//} else if (cds == 0 && closed) { // was open, now closed
//n//currentDoorState.value.int_value = 1; // CLOSED
//n//targetDoorState.value.int_value = 1;  // CLOSED
//n//homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//n//homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
//n//Serial.println("[Door] Manually changed to CLOSED");
//n//}
//n//}
//n// }

//n//// (4 & 5) If door is moving (OPENING or CLOSING), wait 3s, then check sensor
//n////if (doorMoving) {
//n//if (1 == 0) {
//n//unsigned long elapsed = millis() - doorMoveStart;
//n//// wait 3 seconds for door to move
//n//if (elapsed >= 3000) {
//n//doorMoving = false;
//n//bool closed = isDoorClosed();
//n//if (currentDoorState.value.int_value == 2) { // was OPENING
//n//if (!closed) {
//n//// good => door is open
//n//currentDoorState.value.int_value = 0; // OPEN
//n//targetDoorState.value.int_value  = 0; // OPEN
//n//Serial.println("[Door] Now OPEN");
//n//} else {
//n//// sensor says closed => mismatch?
//n//currentDoorState.value.int_value = 1; // CLOSED
//n////n////n////n//targetDoorState.value.int_value  = 1; // CLOSED
//n////n////n//Serial.println("[Door] Opening failed? Door remained CLOSED");
//n//}
//n//} else if (currentDoorState.value.int_value == 3) { // was CLOSING
//n////n//if (closed) {
//n//currentDoorState.value.int_value = 1; // CLOSED
//n//targetDoorState.value.int_value  = 1; // CLOSED
//n////n////n////n//Serial.println("[Door] Now CLOSED");
//n//} else {
//n//currentDoorState.value.int_value = 0; // OPEN
//n//targetDoorState.value.int_value  = 0; // OPEN
//n//Serial.println("[Door] Closing failed? Door remained OPEN");
//n//}
//n//}
//n//homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
//n//homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
//n//  }
//n//  }


// // If door is "opening" (2) but sensor says closed -> keep waiting
// // If sensor says open => set CDS=0
// if (currentDoorState.value.int_value == 2) {
// // opening
// Serial.println("[Door] opening");
// if (sensorVal == 0) {
// // now open
// currentDoorState.value.int_value = 0;
// homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
// targetDoorState.value.int_value = 0;
// homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
// Serial.println("[Door] Now OPEN");
// }
// }
// // If door is "closing" (3) but sensor says open -> keep waiting
// // If sensor says closed => set CDS=1
// else if (currentDoorState.value.int_value == 3) {
// // closing
// Serial.println("[Door] closing");
// if (sensorVal == 1) {
// // now closed
// currentDoorState.value.int_value = 1;
// homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
// targetDoorState.value.int_value = 1;
// homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
// Serial.println("[Door] Now CLOSED");
// }
// }
// // If door is open(0) or closed(1), check if sensor changed
// else if (0 == 1) {
// // If CDS=1 (closed) but sensor says open => mismatch
// // That might happen if door was manually moved
// if ((currentDoorState.value.int_value == 1) && (sensorVal == 0)) {
// currentDoorState.value.int_value = 0;
// homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
// targetDoorState.value.int_value = 0;
// homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
// Serial.println("[Door] Manually changed to OPEN");
// }
// // If CDS=0 (open) but sensor says closed => mismatch
// else if ((currentDoorState.value.int_value == 0) && (sensorVal == 1)) {
// currentDoorState.value.int_value = 1;
// homekit_characteristic_notify(&currentDoorState, currentDoorState.value);
// targetDoorState.value.int_value = 1;
// homekit_characteristic_notify(&targetDoorState, targetDoorState.value);
// Serial.println("[Door] Manually changed to CLOSED");
// }
// }
// }
