#include <ESP8266WiFi.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

//#define doorControlPin 13

// Digital output connected to a relay that activates the door
const uint8_t doorControlPin = 13; // GPIO2 of ESP8266
//int ledPin = 2; // GPIO2 of ESP8266
boolean lightOn = false;

const char ssid[] = WIFI_SSID;
const char password[] = WIFI_PASSWORD;
//const char ssid[] = "your-other-wifi-name";
//const char password[] = "your-other-wifi-password";
ESP8266WebServer server(8043);

void updateRelayPin() {
  int pinDoorValue = lightOn ? 1 : 0;
  digitalWrite(doorControlPin, pinDoorValue);
  int pinLedValue = lightOn ? HIGH : LOW;
  digitalWrite(LED_BUILTIN, pinLedValue);
}







void configureLightOn(boolean turnOn) {
  lightOn = turnOn;
  updateRelayPin();
}

void handleLightOn() {
  Serial.println("Light On");
  configureLightOn(true);
  server.send(200, "application/json", "{\"lightOn\":true}");
  delay(2000);
  Serial.println("Light Off");
  configureLightOn(false);
}

void handleLightOff() {
  Serial.println("Light Off");
  configureLightOn(false);
  server.send(200, "application/json", "{\"lightOn\":false}");
  delay(5000);
}

void handleReset() {
  Serial.println("Resseting ESP");
  server.send(200, "application/json", "{\"lightOn\":Reset}");
  ESP.restart();
}

void handleLightStatus() {
  Serial.print("Status: ");
  String resp = String(String("{\"lightOn\":") + String(lightOn ? "true" : "false") + String("}"));
  Serial.println(resp);
  server.send(200, "application/json", resp);
}

void handleNotFound() {
  String message = "Command Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  for (uint8_t i = 0; i < server.args(); i++) {
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
  }
  server.send(404, "text/plain", message);
}







void setup() {
  pinMode(doorControlPin, OUTPUT);
  digitalWrite(doorControlPin, LOW);

  pinMode(LED_BUILTIN, OUTPUT); ////////////////////

  Serial.begin(115200);
  delay(10);

  // Connect to WiFi network
  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  // check for the presence of the shield:
  if (WiFi.status() == WL_NO_SHIELD) {
    Serial.println("WiFi shield not present");
    while (true);  // don't continue
  }

  //////////////////////////////////////////////////
  WiFi.hostname("Garage3");
  Serial.println("Name: Garage3");

  //WiFi.softAP(AP_SSID, AP_PASSWORD);
  WiFi.begin(ssid, password);
  WiFi.mode(WIFI_STA);

  int errorCounter = 1;
  while (WiFi.status() != WL_CONNECTED) {
    delay(2000);
    Serial.print(".");
    errorCounter ++;
    if (errorCounter > 15)
      handleReset();
  }

  Serial.println("");
  Serial.println("WiFi connected");
  //////////////////////////////////////////////////


  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  //Serial.println(WiFi.macAddress());


  // Start the server
  server.begin();
  Serial.println("Server started");

  if (MDNS.begin("esp8266")) {
    Serial.println("MDNS responder started");
  }

  // print the received signal strength:
  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI):");
  Serial.println(rssi);


  server.on("/light/reset", handleReset);
  server.on("/light/status", handleLightStatus);
  server.on("/light/on", handleLightOn);
  server.on("/light/off", handleLightOff);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");
}





void loop() {
  server.handleClient();
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Signal Lost");
    delay(5000);
    //////////////////////////////////////////////////
    WiFi.hostname("Garage3");
    Serial.println("Name: Garage3");

    //WiFi.softAP(AP_SSID, AP_PASSWORD);
    WiFi.begin(ssid, password);
    WiFi.mode(WIFI_STA);

    int errorCounter = 1;
    while (WiFi.status() != WL_CONNECTED) {
      delay(2000);
      Serial.print(".");
      errorCounter ++;
      if (errorCounter > 15)
        handleReset();
    }

    Serial.println("");
    Serial.println("WiFi connected");
    //////////////////////////////////////////////////
  }
}
