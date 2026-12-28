#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define ADC_PIN 34

#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-1234-1234-1234-abcdef123456"

BLEServer* pServer = nullptr;
BLECharacteristic* pCharacteristic = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

// BLE 연결 상태 확인
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    deviceConnected = true;
    Serial.println("BLE client connected");
  }

  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;
    Serial.println("BLE client disconnected");
  }
};

void setup() {
  Serial.begin(115200);
  pinMode(ADC_PIN, INPUT);

  delay(1000);

  // BLE 장치 초기화
  BLEDevice::init("ESP32_ADC_NOTIFY");

  // BLE 서버 생성
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // BLE 서비스 생성
  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // READ 및 NOTIFY Characteristic 생성
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  // Notify 구독용 CCCD 추가
  pCharacteristic->addDescriptor(new BLE2902());

  // 초기값 설정
  pCharacteristic->setValue("0");

  // 서비스 시작
  pService->start();

  // Advertising 설정 및 시작
  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE advertising started");
  Serial.println("Device: ESP32_ADC_NOTIFY");
  Serial.println("Waiting for client...");
}

void loop() {
  int adcValue = analogRead(ADC_PIN);

  // 연결된 경우에만 Notify 전송
  if (deviceConnected) {
    String adcString = String(adcValue);

    pCharacteristic->setValue(adcString.c_str());
    pCharacteristic->notify();

    Serial.print("Notify sent: ");
    Serial.println(adcValue);
  } else {
    Serial.print("Not connected | ADC: ");
    Serial.println(adcValue);
  }

  // 연결이 해제된 경우 Advertising 재시작
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);

    pServer->startAdvertising();

    Serial.println("Advertising restarted");
    Serial.println("Waiting for client...");

    oldDeviceConnected = deviceConnected;
  }

  // 새 연결 확인
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }

  delay(1000);
}