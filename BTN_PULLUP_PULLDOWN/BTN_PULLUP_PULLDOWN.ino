#define BTN_PIN 4
void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT);
}

void loop() {
  Serial.println(digitalRead(BTN_PIN));
  delay(200);
}
