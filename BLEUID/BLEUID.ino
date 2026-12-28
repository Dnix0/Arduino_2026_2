#include <SPI.h>
#include <MFRC522.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// MFRC522 핀 설정
#define SS_PIN 5
#define RST_PIN 22

// BLE UUID
#define SERVICE_UUID \
  "12345678-1234-1234-1234-1234567890ab"

#define NOTIFY_CHAR_UUID \
  "abcd1234-1234-1234-1234-abcdef123456"

// 등록된 RFID 카드 UID
// 반드시 실제 카드 UID로 변경
const String REGISTERED_UID = "00 00 00 00";

MFRC522 rfid(SS_PIN, RST_PIN);

BLEServer* pServer = nullptr;
BLECharacteristic* pNotifyChar = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

// 같은 카드를 계속 대고 있을 때 반복 전송 방지
String lastUID = "";
unsigned long lastReadTime = 0;
const unsigned long repeatBlockTime = 2000;

// BLE 연결 상태 콜백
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

// UID 바이트를 문자열로 변환
String getUIDString() {
  String uidString = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (i > 0) {
      uidString += " ";
    }

    if (rfid.uid.uidByte[i] < 0x10) {
      uidString += "0";
    }

    uidString += String(rfid.uid.uidByte[i], HEX);
  }

  uidString.toUpperCase();
  return uidString;
}

// BLE Notify 전송 함수
void sendNotification(const String& message) {
  pNotifyChar->setValue(message.c_str());

  if (deviceConnected) {
    pNotifyChar->notify();

    Serial.print("Notify sent: ");
    Serial.println(message);
  } else {
    Serial.print("BLE not connected: ");
    Serial.println(message);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // SPI 및 MFRC522 초기화
  SPI.begin(18, 19, 23, SS_PIN);
  rfid.PCD_Init();

  Serial.println("MFRC522 initialized");
  Serial.println("Place RFID card near the reader");

  // BLE 초기화
  BLEDevice::init("ESP32_RFID_ACCESS");

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // Notify용 Characteristic
  pNotifyChar = pService->createCharacteristic(
    NOTIFY_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  // Notify 구독에 필요한 CCCD
  pNotifyChar->addDescriptor(new BLE2902());
  pNotifyChar->setValue("RFID READY");

  pService->start();

  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE advertising started");
  Serial.println("Device name: ESP32_RFID_ACCESS");
  Serial.print("Registered UID: ");
  Serial.println(REGISTERED_UID);
}

void loop() {
  // 새 RFID 카드가 감지되지 않으면 종료
  if (!rfid.PICC_IsNewCardPresent()) {
    restartAdvertisingIfNeeded();
    delay(20);
    return;
  }

  // UID 읽기에 실패하면 종료
  if (!rfid.PICC_ReadCardSerial()) {
    restartAdvertisingIfNeeded();
    delay(20);
    return;
  }

  String currentUID = getUIDString();

  // 같은 카드를 짧은 시간 안에 반복 처리하지 않음
  if (
    currentUID == lastUID &&
    millis() - lastReadTime < repeatBlockTime
  ) {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return;
  }

  lastUID = currentUID;
  lastReadTime = millis();

  Serial.print("Scanned UID: ");
  Serial.println(currentUID);

  String message;

  if (currentUID == REGISTERED_UID) {
    message = "Access Granted";

    Serial.println("Access Granted");
  } else {
    message = "Access Denied";

    Serial.println("Access Denied");
  }

  sendNotification(message);

  // 카드 통신 종료
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  restartAdvertisingIfNeeded();

  delay(500);
}

// 연결 해제 후 BLE Advertising 재시작
void restartAdvertisingIfNeeded() {
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);

    pServer->startAdvertising();

    Serial.println("Advertising restarted");
    oldDeviceConnected = false;
  }

  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = true;
  }
}