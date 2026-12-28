#define LDR_PIN 36
void setup() {
  Serial.begin(115200);
}

void loop() {
  int light = analogRead(LDR_PIN);
  Serial.println(light);
  delay(200);
}
