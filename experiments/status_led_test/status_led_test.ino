const uint8_t G_GREEN = 12; // GPI16 of ESP8266
const uint8_t G_YELLOW = 13; // GPI16 of ESP8266
const uint8_t G_RED = 15; // GPI16 of ESP8266

void setup() {
  // put your setup code here, to run once:
  setpin(G_GREEN);
  setpin(G_YELLOW);
  setpin(G_RED);
}
void setpin(uint8_t pin)
{
  pinMode(pin, OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  flash(G_GREEN);
  flash(G_YELLOW);
  flash(G_RED);
}

void flash(uint8_t pin)
{
  digitalWrite(pin, HIGH);
  delay(100);
  digitalWrite(pin, LOW);
}

