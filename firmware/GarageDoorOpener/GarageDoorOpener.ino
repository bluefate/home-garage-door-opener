// #include <HomeKitAccessory.h>
// #include <HomeKitCharacteristics.h>
// #include <HomeKitService.h>
// #include <HKServer.h>
// #include <WiFiClient.h>
// // #include <ESP8266WiFi.h>
// // #include <WiFiClient.h>
// // #include <ESP8266WebServer.h>
// #include <ESP8266mDNS.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in

#include <ESP8266WiFi.h>
#include <Arduino.h>
#include <arduino_homekit_server.h>

// #include <HomeKitAccessory.h>
// #include <HomeKitService.h>
#include <WiFiClient.h>
#include <ESP8266mDNS.h>

const uint8_t DOOR_CONTROL_PIN = 13;
const char SSID[] = WIFI_SSID;
const char PASSWORD[] = WIFI_PASSWORD;

HomeKitAccessory *hkAccessory;
HomeKitService *lightService;
WiFiServer *server;

void setup() {
  pinMode(DOOR_CONTROL_PIN, OUTPUT);
  digitalWrite(DOOR_CONTROL_PIN, LOW);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.hostname("Garage3");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  hkAccessory = new HomeKitAccessory("Garage Light", "ESP8266 by John", "1.0.0", &arduino_homekit_password);
  lightService = new HomeKitService(Lightbulb);
  hkAccessory->addService(lightService);
  lightService->getCharacteristic(On)->onGet([](){
    return isLightOn;
  });
  lightService->getCharacteristic(On)->onSet([](bool on){
    isLightOn = on;
    updateRelayPin();
  });

  hkAccessory->begin();
  hkAccessory->getServer()->begin();

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  hkAccessory->loop();
}

void updateRelayPin() {
  int doorPinValue = isLightOn ? HIGH : LOW;
  digitalWrite(DOOR_CONTROL_PIN, doorPinValue);
  digitalWrite(LED_BUILTIN, doorPinValue);
  lightService->getCharacteristic(On)->setValue(isLightOn);
}

void resetEsp() {
  Serial.println("Resetting ESP");
  ESP.restart();
}




// #accessory in HomeKit
// HomeKitAccessory accessory("Garage Door Opener", "esp8266 by John", "1.0.0", AccessoryCategory::GarageDoorOpener);

// #services provided by accessory
// HomeKitService garageOpener(HomeKitServiceType::GarageDoorOpener);

// #characteristics for the service
// HomeKitCharacteristics::createCharacteristic(CharacteristicType::CurrentDoorState, {0}, [](const CharacteristicChangeCallbackArgs arg) {
//   arg.characteristic->setValue(0);
// });

// HomeKitCharacteristics::createCharacteristic(CharacteristicType::TargetDoorState, {0, 1}, [](const CharacteristicChangeCallbackArgs arg) {
//   if (arg.oldValue != arg.newValue) {
//     if (arg.newValue == 1) {
//       turnOnLight();
//     } else {
//       turnOffLight();
//     }
//   }
// });




// const uint8_t DOOR_CONTROL_PIN = 13;
// const char SSID[] = WIFI_SSID;
// const char PASSWORD[] = WIFI_PASSWORD;
// const uint16_t SERVER_PORT = 8043;
// unsigned long lastCheckTime = 0;
// const unsigned long checkInterval = 5000; // check every 5 seconds

// ESP8266WebServer server(SERVER_PORT);

// bool isLightOn = false;

// void updateRelayPin() {
//   int doorPinValue = isLightOn ? HIGH : LOW;
//   digitalWrite(DOOR_CONTROL_PIN, doorPinValue);
//   digitalWrite(LED_BUILTIN, doorPinValue);
// }

// void turnOnLight() {
//   Serial.println("Light On");
//   isLightOn = true;
//   updateRelayPin();
//   server.send(200, "application/json", "{\"lightOn\":true}");
//   delay(2000);
//   Serial.println("Light Off");
//   isLightOn = false;
//   updateRelayPin();
// }

// void turnOffLight() {
//   Serial.println("Light Off");
//   isLightOn = false;
//   updateRelayPin();
//   server.send(200, "application/json", "{\"lightOn\":false}");
//   delay(5000);
// }

// void resetEsp() {
//   Serial.println("Resetting ESP");
//   server.send(200, "application/json", "{\"lightOn\":\"Reset\"}");
//   ESP.restart();
// }

// void getLightStatus() {
//   String response = "{\"lightOn\":" + String(isLightOn) + "}";
//   server.send(200, "application/json", response);
// }

// void hello() {
//   server.send(200, "application/json", "hello!");
// }

// void handleNotFound() {
//   String message = "Command Not Found\n\n";
//   message = message + "URI: " + server.uri() + "\n";
//   message = message + "Method: " + (server.method() == HTTP_GET ? "GET" : "POST") + "\n";
//   message = message + "Arguments: " + String(server.args()) + "\n";
//   for (uint8_t i = 0; i < server.args(); i++) {
//     message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
//   }
//   server.send(404, "text/plain", message);
// }

// void doConnection(){
//   // Connect to WiFi network
//   Serial.println();
//   Serial.print("Connecting to ");
//   Serial.println(SSID);

//   WiFi.persistent(false);
//   WiFi.disconnect(false);
//   WiFi.setAutoReconnect(true);
//   WiFi.mode(WIFI_STA);
//   WiFi.hostname("Garage3");
//   WiFi.begin(SSID, PASSWORD);

//   // int err = 1;
//   // bool isConnected = false;
//   // unsigned long startTime = millis();
//   // const unsigned long timeout = 15000; // 15 seconds timeout
//   // while (!isConnected && (millis() - startTime < timeout)) {
//   //   if (WiFi.status() == WL_CONNECTED) {
//   //     isConnected = true;
//   //   } else {
//   //     delay(2000);
//   //     Serial.print(".");
//   //     err ++;
//   //   }
//   // }
//   // if (!isConnected) {
//   //   Serial.println("");
//   //   Serial.println("Connection timed out");
//   //   resetEsp();
//   // }
  
//   Serial.println("");
//   Serial.println("WiFi connected");
//   Serial.print("IP address: ");
//   Serial.println(WiFi.localIP());

//   // Start the server
//   server.begin();
//   // allow to be discovered - hostname
//   if (MDNS.begin("esp8266")) {
//     Serial.println("MDNS responder started");
//   }
// }

// void setup() {
//   pinMode(DOOR_CONTROL_PIN, OUTPUT);
//   digitalWrite(DOOR_CONTROL_PIN, LOW);
//   pinMode(LED_BUILTIN, OUTPUT);
//   Serial.begin(115200);
//   delay(10);

//   doConnection();
//   server.on("/", hello);
//   server.on("/light/reset", resetEsp);
//   server.on("/light/status", getLightStatus);
//   server.on("/light/on", turnOnLight);
//   server.on("/light/off", turnOffLight);
//   server.onNotFound(handleNotFound);
//   server.begin();
//   Serial.println("HTTP server started");
// }

// void loop() {
//   server.handleClient();
  
//   // if (WiFi.status() != WL_CONNECTED) {
//   //   unsigned long elapsedTime = millis() - lastCheckTime;
//   //   if (elapsedTime >= checkInterval) {
//   //     lastCheckTime = millis();
//   //     Serial.println("Signal Lost");
//   //     doConnection();
//   //   }
//   // }
   
// }
