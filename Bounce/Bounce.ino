#define BTN_PIN 4
int prevState = HIGH;
void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT);
}

void loop() {
  int state = digitalRead(BTN_PIN);
  if(state != prevState){
    Serial.print(millis());
    Serial.print(" : ");
    Serial.println(state);
    prevState = state;
  }
}
