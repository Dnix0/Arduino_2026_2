#define BTN_PIN 4

int prevState = HIGH;
int count = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
}

void loop() {
  int state = digitalRead(BTN_PIN);

  if (prevState == HIGH && state == LOW) {
    count++;
    Serial.println(count);
  }

  prevState = state;
}