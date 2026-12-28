#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// 센서 입력 핀
#define SENSOR_PIN 34

// BLE 장치 이름
#define DEVICE_NAME "ESP32_SENSOR_PERIPHERAL"

// Peripheral과 Central에서 동일하게 사용해야 하는 UUID
#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define SENSOR_CHAR_UUID "abcd1234-1234-1234-1234-abcdef123456"

BLEServer* pServer = nullptr;
BLECharacteristic* pSensorCharacteristic = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;


// ==================================================
// Central 연결 상태 콜백
// ==================================================

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    deviceConnected = true;

    Serial.println("Central connected");
  }

  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;

    Serial.println("Central disconnected");
  }
};


// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(SENSOR_PIN, INPUT);

  // BLE Peripheral 초기화
  BLEDevice::init(DEVICE_NAME);

  // BLE 서버 생성
  pServer = BLEDevice::createServer();

  pServer->setCallbacks(
    new MyServerCallbacks()
  );

  // BLE 서비스 생성
  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // 센서값 전송용 Characteristic 생성
  pSensorCharacteristic =
    pService->createCharacteristic(
      SENSOR_CHAR_UUID,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_NOTIFY
    );

  // Central이 Notify를 구독할 수 있도록 CCCD 추가
  pSensorCharacteristic->addDescriptor(
    new BLE2902()
  );

  // Characteristic 초기값
  pSensorCharacteristic->setValue("0");

  // 서비스 시작
  pService->start();

  // Advertising 설정
  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("Peripheral started");
  Serial.println("Device: ESP32_SENSOR_PERIPHERAL");
  Serial.println("Waiting for Central");
}


// ==================================================
// 반복 실행
// ==================================================

void loop() {
  // GPIO34의 아날로그 센서값 측정
  int sensorValue = analogRead(SENSOR_PIN);

  // 정수를 문자열로 변환
  char buffer[16];

  snprintf(
    buffer,
    sizeof(buffer),
    "%d",
    sensorValue
  );

  // READ 시에도 최신값이 나오도록 항상 갱신
  pSensorCharacteristic->setValue(buffer);

  // Central이 연결되어 있을 때만 Notify 전송
  if (deviceConnected) {
    pSensorCharacteristic->notify();

    Serial.print("Notify sent: ");
    Serial.println(buffer);
  } else {
    Serial.print("Waiting | Sensor: ");
    Serial.println(buffer);
  }

  // 연결이 해제된 경우 Advertising 재시작
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);

    pServer->startAdvertising();

    Serial.println("Advertising restarted");
    Serial.println("Waiting for Central");

    oldDeviceConnected = false;
  }

  // 새 연결 상태 저장
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = true;
  }

  delay(1000);
}