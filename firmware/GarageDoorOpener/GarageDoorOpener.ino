#include <ESP8266WiFi.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

//#define ControlPinDoor 13

// Digital output connected to a relay that activates the door
const int ControlPinDoor = 13; // GPIO2 of ESP8266
const int ControlPinButton = 15; 

//int ledPin = 2; // GPIO2 of ESP8266
boolean lightOn = false;

//const char ssid[]     = "your-other-wifi-name";
//const char password[] = "your-other-wifi-password";
const char ssid[]     = WIFI_SSID;
const char password[] = WIFI_PASSWORD;

//WiFiServer server(80);//Service Port
ESP8266WebServer server(8043);

void updateRelayPin() {
  int pinDoorValue = lightOn ? 1 : 0;
  digitalWrite(ControlPinDoor, pinDoorValue);
 int pinLedValue = lightOn ? HIGH : LOW;
  digitalWrite(LED_BUILTIN, pinLedValue);
}

void configureLightOn(boolean turnOn) {
  lightOn = turnOn;
  updateRelayPin();  
}

boolean working = false;

void handleLightOn() {
  if (working == false)
  {
    working = true;
    configureLightOn(true);
    delay(1000); 
    configureLightOn(false);
    server.send(200, "application/json", "{\"lightOn\":true}");
    Serial.println("Light On");

    delay(1000); 
    working = false;
  }
  else
  {
    Serial.println("Already Running...");
  }
}

void handleLightOff() {
  configureLightOn(false);
  server.send(200, "application/json", "{\"lightOn\":false}");
  Serial.println("Light Off");
}


void handleLightStatus() {
  String resp = String(String("{\"lightOn\":") + String(lightOn ? "true" : "false") + String("}"));
  server.send(200, "application/json", resp);
  Serial.println(resp);
}



void handleNotFound() {
  String message = "Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
//  message += "\nArguments: ";
//  message += server.args();
//  message += "\n";
//  for (uint8_t i = 0; i < server.args(); i++){
//    message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
// }
  server.send(404, "text/plain", message);
}


void WIFI_Connect()
{
  if (WiFi.status() != WL_CONNECTED) { 
    WiFi.disconnect();
    Serial.println("--- reconnecting ----");
    WiFi.hostname("Garage3");
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    WiFi.begin(ssid, password);
    WiFi.mode(WIFI_STA);
    for (int i = 0; i < 25; i++)
    {
      if ( WiFi.status() != WL_CONNECTED ) {
        delay(500);
        Serial.print(".");
        }
    }
    Serial.println("");
  }
}
 
void setup() {
  // form feed (clear screen)
  Serial.write(12);
  
  pinMode(ControlPinDoor, OUTPUT);
  digitalWrite(ControlPinDoor, LOW);

  pinMode(ControlPinButton, INPUT);
  digitalWrite(ControlPinButton, LOW);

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
    while(true);  // don't continue
  } 

  
  // *********************************************   
  Serial.println("--- Connecting ----"); 
  WiFi.hostname("Garage3");
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  WiFi.begin(ssid, password);
  WiFi.mode(WIFI_STA);
  while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
  // *********************************************
    
  Serial.println("");
  Serial.println("WiFi connected");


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

  
  server.on("/light/status", handleLightStatus);
  server.on("/light/on", handleLightOn);
  server.on("/light/off", handleLightOff);
  
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("HTTP server started");
}





void loop() {
  server.handleClient();

  if (digitalRead(ControlPinButton) == HIGH )  {
    Serial.println("Light Button Preset");
    handleLightOn();
  }

  WIFI_Connect();


  
  
}
