#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel 설정
#define NEO_PIN 23
#define NUMPIXELS 8
#define BRIGHTNESS 60

Adafruit_NeoPixel pixels(
  NUMPIXELS,
  NEO_PIN,
  NEO_GRB + NEO_KHZ800
);

// 원하는 색으로 모든 픽셀 채우기
void setColor(uint8_t r, uint8_t g, uint8_t b) {
  pixels.setBrightness(BRIGHTNESS);

  for (int i = 0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(i, pixels.Color(r, g, b));
  }

  pixels.show();
}

void setup() {
  Serial.begin(115200);

  // NeoPixel 초기화
  pixels.begin();
  pixels.clear();
  pixels.show();

  Serial.println("NeoPixel test started");
}

void loop() {
  // 빨간색
  Serial.println("RED");
  setColor(255, 0, 0);
  delay(1000);

  // 초록색
  Serial.println("GREEN");
  setColor(0, 255, 0);
  delay(1000);

  // 파란색
  Serial.println("BLUE");
  setColor(0, 0, 255);
  delay(1000);

  // 흰색
  Serial.println("WHITE");
  setColor(255, 255, 255);
  delay(1000);

  // 끄기
  Serial.println("OFF");
  setColor(0, 0, 0);
  delay(1000);
}