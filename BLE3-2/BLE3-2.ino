#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel 설정
#define NEO_PIN 23
#define NUMPIXELS 8
#define BRIGHTNESS 60

// BLE UUID
#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-1234-1234-1234-abcdef123456"

Adafruit_NeoPixel pixels(
  NUMPIXELS,
  NEO_PIN,
  NEO_GRB + NEO_KHZ800
);

BLEServer* pServer = nullptr;
BLECharacteristic* pCharacteristic = nullptr;

bool deviceConnected = false;

// 모든 NeoPixel을 지정한 색으로 변경
void setColor(uint8_t red, uint8_t green, uint8_t blue) {
  pixels.setBrightness(BRIGHTNESS);

  for (int i = 0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(
      i,
      pixels.Color(red, green, blue)
    );
  }

  pixels.show();
}

// 스마트폰 연결 상태 확인
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    deviceConnected = true;
    Serial.println("BLE client connected");
  }

  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;
    Serial.println("BLE client disconnected");

    delay(500);
    pServer->startAdvertising();

    Serial.println("Advertising restarted");
  }
};

// Characteristic에 값이 기록될 때 자동 실행
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) override {
    String command = pCharacteristic->getValue();

    // 빈 데이터 무시
    if (command.length() == 0) {
      return;
    }

    // 앞뒤 공백 제거 및 대문자로 변환
    command.trim();
    command.toUpperCase();

    Serial.print("Received command: ");
    Serial.println(command);

    if (command == "RED") {
      setColor(255, 0, 0);
      Serial.println("NeoPixel: RED");
    }
    else if (command == "GREEN") {
      setColor(0, 255, 0);
      Serial.println("NeoPixel: GREEN");
    }
    else if (command == "BLUE") {
      setColor(0, 0, 255);
      Serial.println("NeoPixel: BLUE");
    }
    else if (command == "WHITE") {
      setColor(255, 255, 255);
      Serial.println("NeoPixel: WHITE");
    }
    else if (command == "YELLOW") {
      setColor(255, 255, 0);
      Serial.println("NeoPixel: YELLOW");
    }
    else if (command == "PURPLE") {
      setColor(255, 0, 255);
      Serial.println("NeoPixel: PURPLE");
    }
    else if (command == "OFF") {
      setColor(0, 0, 0);
      Serial.println("NeoPixel: OFF");
    }
    else {
      Serial.println("Unknown command");
      Serial.println(
        "Available: RED, GREEN, BLUE, WHITE, "
        "YELLOW, PURPLE, OFF"
      );
    }
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);

  // NeoPixel 초기화
  pixels.begin();
  pixels.clear();
  pixels.setBrightness(BRIGHTNESS);
  pixels.show();

  // 시작 상태: 꺼짐
  setColor(0, 0, 0);

  Serial.println("NeoPixel initialized");

  // BLE 장치 초기화
  BLEDevice::init("ESP32_LED_CONTROL_2_jm");

  // BLE 서버 생성
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // BLE 서비스 생성
  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // Write 권한을 가진 Characteristic 생성
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR
  );

  // 스마트폰이 값을 쓸 때 실행할 콜백 등록
  pCharacteristic->setCallbacks(new MyCallbacks());

  // 초기값 설정
  pCharacteristic->setValue("READY");

  // 서비스 시작
  pService->start();

  // Advertising 설정
  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE advertising started");
  Serial.println("Device name: ESP32_LED_CONTROL");
  Serial.println("Waiting for smartphone...");
}

void loop() {
  // 실제 LED 제어는 onWrite()에서 수행됨
  // 스마트폰이 값을 쓸 때 onWrite()가 자동 호출됨
  delay(1000);
}