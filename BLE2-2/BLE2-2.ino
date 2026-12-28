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

void setup() {
  Serial.begin(115200);
  pinMode(ADC_PIN, INPUT);

  BLEDevice::init("ESP32_ADC_NOTIFY");

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  pCharacteristic->addDescriptor(new BLE2902());
  pCharacteristic->setValue("0");

  pService->start();

  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE advertising started");
  Serial.println("Device name: ESP32_ADC_NOTIFY");
  Serial.println("Waiting for client");
}

void loop() {
  int adcValue = analogRead(ADC_PIN);

  char buffer[10];
  snprintf(buffer, sizeof(buffer), "%d", adcValue);

  pCharacteristic->setValue(buffer);

  if (deviceConnected) {
    pCharacteristic->notify();

    Serial.print("Notify sent: ");
    Serial.println(buffer);
  } else {
    Serial.print("Waiting for BLE client | ADC: ");
    Serial.println(buffer);
  }

  delay(1000);
}