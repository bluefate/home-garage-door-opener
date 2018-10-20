#include <ESP8266WiFi.h>
#include "SevSeg.h"

const uint8_t pin0 = 16;
const uint8_t pin1 = 5;
const uint8_t pin2 = 4;
const uint8_t pin3 = 0;
const uint8_t pin4 = 2;
const uint8_t pin5 = 14;
const uint8_t pin6 = 12;
const uint8_t pin7 = 13;
const uint8_t pin8 = 15;
const uint8_t pin9 = 3;
const uint8_t pin10 = 1;
const uint8_t pin11 = 10;
const uint8_t pin12 = 9;
SevSeg sevseg; 

void setup(){
  pinMode(pin0, OUTPUT); 
  pinMode(pin1, OUTPUT); 
  pinMode(pin2, OUTPUT); 
  pinMode(pin3, OUTPUT); 
  pinMode(pin4, OUTPUT); 
  pinMode(pin5, OUTPUT); 
  pinMode(pin6, OUTPUT); 
  pinMode(pin7, OUTPUT); 
  pinMode(pin8, OUTPUT); 
  pinMode(pin9, OUTPUT);
  pinMode(pin10, OUTPUT); 
  pinMode(pin11, OUTPUT); 
  pinMode(pin12, OUTPUT);
  
  byte numDigits = 1; // number of digits
  byte digitPins[] = {}; //(D1, D2, D3, D4 )
  byte segmentPins[] = {pin0, pin1, pin2, pin3, pin4, pin5, pin6, pin7  }; //(A, B, C, D, E, F, G, DP )

  bool resistorsOnSegments = true; 
  bool updateWithDelaysIn = true;
  byte hardwareConfig = COMMON_CATHODE; 
  sevseg.begin(hardwareConfig, numDigits, digitPins, segmentPins, resistorsOnSegments);
  sevseg.setBrightness(90);
}


char testStrings[23][1];

void loop() {
 

  strcpy(testStrings[0], "A");
  strcpy(testStrings[1], "B");
  strcpy(testStrings[2], "C");
  strcpy(testStrings[3], "D");
  strcpy(testStrings[4], "E");
  strcpy(testStrings[5], "F");
  strcpy(testStrings[6], "H");
  strcpy(testStrings[7], " ");
  strcpy(testStrings[8], "J");
  strcpy(testStrings[9], "L");
  strcpy(testStrings[10], "P");
  strcpy(testStrings[11], "T");
  strcpy(testStrings[12], "U");
  strcpy(testStrings[13], "0");
  strcpy(testStrings[14], "1");
  strcpy(testStrings[15], "2");
  strcpy(testStrings[16], "3");
  strcpy(testStrings[17], "4");
  strcpy(testStrings[18], "5");
  strcpy(testStrings[19], "6");
  strcpy(testStrings[20], "7");
  strcpy(testStrings[21], "8");
  strcpy(testStrings[22], "9");
  strcpy(testStrings[23], "0");
  
    for(int i = 0; i < 24; i++)
    {
      sevseg.setChars(testStrings[i]);
      delay(1000);
      sevseg.refreshDisplay(); 
    }
    
  //  for(int i = 0; i < 10; i++)
   // {
   //   sevseg.setNumber(i, 1);
    //  delay(1000);
   //   sevseg.refreshDisplay(); 
  //  }
}


