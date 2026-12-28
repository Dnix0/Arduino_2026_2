#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

void setup() {
  Serial.begin(115200);
  // ① BLE 장치 초기화
  BLEDevice::init("ESP32_BLE_TEST");
  // ② BLE 서버 생성
  BLEServer *pServer = BLEDevice::createServer();
  // ③ Advertising 시작
  BLEAdvertising *pAdvertising =
      BLEDevice::getAdvertising();
  pAdvertising->start();

  Serial.println("Advertising 시작됨...");
}

void loop() {
  delay(2000);
}
