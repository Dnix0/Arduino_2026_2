#define pin 4
void setup() {
  Serial.begin(115200);
  pinMode(pin, INPUT_PULLDOWN);
}

void loop() {
  pinMode(pin, INPUT_PULLDOWN);
  Serial.println(digitalRead(pin));
  delay(200);
}
