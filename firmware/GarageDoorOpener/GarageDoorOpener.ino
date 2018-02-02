#include <ESP8266WiFi.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in
 

// Digital output connected to a relay that activates the door
const uint8_t doorControlPin = 2; // GPIO2 of ESP8266
//int ledPin = 2; // GPIO2 of ESP8266


char ssid[] = WIFI_SSID;
char password[] = WIFI_PASSWORD;
WiFiServer server(80);//Service Port

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xDE };




 
void setup() {
  pinMode(doorControlPin, OUTPUT);
  //digitalWrite(doorControlPin, LOW);

  Serial.begin(115200);
  delay(10);
  
  // Connect to WiFi network
  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.hostname("Garage2");
  WiFi.begin(ssid, password);

   
  while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    
  Serial.println("");
  Serial.println("WiFi connected");


  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  //Serial.println(WiFi.macAddress());

   
  // Start the server
  server.begin();
  Serial.println("Server started");


}



 
void loop() {
  // Check if a client has connected
  WiFiClient client = server.available();
  if (!client) {
    return;
  }
   
  // Wait until the client sends some data
  Serial.println("new client");
  while(!client.available()){
    delay(1);
  }
   
  // Read the first line of the request
  String request = client.readStringUntil('\r');
  Serial.println(request);
  client.flush();
   
  // Match the request
 
  int value = LOW;

if (request.indexOf("/LED=ON") != -1) {
  digitalWrite(doorControlPin, HIGH);
  value = HIGH;
}
else {
    digitalWrite(doorControlPin, LOW);
    value = HIGH;
}

 
  
   
  // Return the response
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println(""); //  do not forget this one
  client.println("<!DOCTYPE HTML>");
  client.println("<html>");
   
  client.print("Led pin is now: ");
   
  if(value == HIGH) {
    client.print("On");  
  } else {
    client.print("Off");
  }
  client.println("<br><br>");
  client.println("Click <a href=\"/LED=ON\">here</a> turn the LED on pin 2 ON<br>");
  client.println("Click <a href=\"/LED=OFF\">here</a> turn the LED on pin 2 OFF<br>");
  client.println("</html>");
 
  delay(1);
  Serial.println("Client disconnected");
  Serial.println("");
}
