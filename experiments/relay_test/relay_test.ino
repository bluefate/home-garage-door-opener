


#define CH1 1

void setup() {
  // put your setup code here, to run once:
  pinMode(CH1, OUTPUT); // purple
}

void loop() {
  // put your main code here, to run repeatedly:
  digitalWrite(CH1, HIGH);  //Relay 3 switches to NO
   delay(5000);
   digitalWrite(CH1,LOW);    //Relay 3 switches to NC
   delay(5000);
}
