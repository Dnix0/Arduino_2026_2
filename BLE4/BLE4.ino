#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define ADC_PIN 34
#define LED_PIN 2

#define SERVICE_UUID \
  "12345678-1234-1234-1234-1234567890ab"

#define NOTIFY_CHAR_UUID \
  "abcd1234-1234-1234-1234-abcdef123456"

#define WRITE_CHAR_UUID \
  "abcd1234-1234-1234-1234-abcdef123457"

BLEServer* pServer = nullptr;
BLECharacteristic* pNotifyChar = nullptr;
BLECharacteristic* pWriteChar = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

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

class MyWriteCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) override {
    String value = pCharacteristic->getValue();

    if (value.length() == 0) {
      return;
    }

    value.trim();
    value.toUpperCase();

    Serial.print("Received command: ");
    Serial.println(value);

    if (value == "ON") {
      digitalWrite(LED_PIN, HIGH);
      pWriteChar->setValue("ON");
      Serial.println("LED ON");
    }
    else if (value == "OFF") {
      digitalWrite(LED_PIN, LOW);
      pWriteChar->setValue("OFF");
      Serial.println("LED OFF");
    }
    else {
      Serial.println("Unknown command");
      Serial.println("Use ON or OFF");
    }
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(ADC_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);

  BLEDevice::init("ESP32_ADC_LED_jjm");

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  pNotifyChar = pService->createCharacteristic(
    NOTIFY_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  pNotifyChar->addDescriptor(new BLE2902());
  pNotifyChar->setValue("0");

  pWriteChar = pService->createCharacteristic(
    WRITE_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR
  );

  pWriteChar->setCallbacks(new MyWriteCallbacks());
  pWriteChar->setValue("READY");

  pService->start();

  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);

  BLEDevice::startAdvertising();

  Serial.println("BLE advertising started");
  Serial.println("Device name: ESP32_ADC_LED_jjm");
  Serial.println("Waiting for smartphone");
}

void loop() {
  int adcValue = analogRead(ADC_PIN);

  char buffer[10];
  snprintf(
    buffer,
    sizeof(buffer),
    "%d",
    adcValue
  );

  pNotifyChar->setValue(buffer);

  if (deviceConnected) {
    pNotifyChar->notify();

    Serial.print("Notify sent: ");
    Serial.println(buffer);
  }
  else {
    Serial.print("Not connected | ADC: ");
    Serial.println(buffer);
  }

  if (!deviceConnected && oldDeviceConnected) {
    delay(500);

    pServer->startAdvertising();

    Serial.println("Advertising restarted");
    Serial.println("Waiting for smartphone");

    oldDeviceConnected = false;
  }

  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = true;
  }

  delay(1000);
}