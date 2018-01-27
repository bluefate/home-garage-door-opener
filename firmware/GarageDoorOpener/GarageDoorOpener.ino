#include <ESP8266WiFi.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in

// NODEMCU 0.9
// WPA2-PSK cannot be use.. must use combination of WPA and WPA2
 

// Digital output connected to a relay that activates the door
const uint8_t doorControlPin = 13; // GPIO2 of ESP8266
//int ledPin = 2; // GPIO2 of ESP8266


const char ssid[]     = WIFI_SSID;
const char password[] = WIFI_PASSWORD;
WiFiServer server(80); //Service Port

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xDE };




 
void setup() {
  pinMode(doorControlPin, OUTPUT);
  //pinMode(LED_BUILTIN, OUTPUT);
  
  //digitalWrite(doorControlPin, LOW);
  Serial.begin(115200);
  while (!Serial) {
    ; // wait for serial port to connect. Needed for Leonardo only
  }
  Serial.flush();

  // check for the presence of the shield:
  if (WiFi.status() == WL_NO_SHIELD) {
    Serial.println("WiFi shield not present"); 
    while(true);  // don't continue
  } 
  
  WiFi.softAP(AP_SSID, AP_PASSWORD);
   
  // Connect to WiFi network
  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);


  WiFi.hostname("Garage");
  WiFi.disconnect(true);
  WiFi.setAutoConnect(true);

  WiFi.mode(WIFI_STA);


  //WiFi.printDiag(Serial);
  
  WiFi.begin(ssid, password);

  int i = 0;
  while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(WiFi.status());
      Serial.print(".");
      i = i + 1;
      if (i ==30)
      {
        i = 0;
        Serial.println();
         Serial.println("Cannot connect");
      }
    }
    
  Serial.println("");
  Serial.println("WiFi connected");


  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  //Serial.println(WiFi.macAddress());


  // print the received signal strength:
  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI):");
  Serial.println(rssi);

   
  // Start the server
  server.begin();

   Serial.printf("Web server started, open %s in a web browser\n", WiFi.localIP().toString().c_str());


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
 // client.println("Connection: close");
  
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
  client.println("<a href=\"/LED=ON\">Click here</a> to turn the LED on pin 2 ON<br>");
  client.println("<a href=\"/LED=OFF\">Click here</a> to turn the LED on pin 2 OFF<br>");

  client.println("</html>");
 
  delay(1);
    // close the connection:
   // client.stop();
  Serial.println("Client disconnected");
  Serial.println("");
}
