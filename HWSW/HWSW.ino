#define BTN_PIN 4
#define DEBOUNCE_MS 50

int prevState = HIGH;
int count = 0;
unsigned long lastPressTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
}

void loop() {
  int state = digitalRead(BTN_PIN);

  if (prevState == HIGH && state == LOW) {
    if (millis() - lastPressTime > DEBOUNCE_MS) {
      count++;
      Serial.println(count);
      lastPressTime = millis();
    }
  }

  prevState = state;
}