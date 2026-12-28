#define BTN_PIN 4
#define DEBOUNCE_MS 5 // 기존 40 또는 50과 비교

int previousState = HIGH;
int count = 0;
unsigned long lastPressTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.println("5ms SW 디바운싱 실험 시작");
}

void loop() {
  int currentState = digitalRead(BTN_PIN);

  if (previousState == HIGH && currentState == LOW) {
    if (millis() - lastPressTime > DEBOUNCE_MS) {
      count++;
      lastPressTime = millis();

      Serial.print("count: ");
      Serial.println(count);
    }
  }

  previousState = currentState;
}