#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel 설정
#define NEO_PIN 23
#define NUMPIXELS 8

// BLE UUID
#define SERVICE_UUID \
  "12345678-1234-1234-1234-1234567890ab"

#define WRITE_CHAR_UUID \
  "abcd1234-1234-1234-1234-abcdef123457"

Adafruit_NeoPixel pixels(
  NUMPIXELS,
  NEO_PIN,
  NEO_GRB + NEO_KHZ800
);

BLEServer* pServer = nullptr;
BLECharacteristic* pWriteChar = nullptr;

int currentBrightness = 60;

// RGB 값을 0~255 범위로 제한
int limitColor(int value) {
  return constrain(value, 0, 255);
}

// 모든 LED를 같은 색으로 설정
void setAllColor(int red, int green, int blue) {
  red = limitColor(red);
  green = limitColor(green);
  blue = limitColor(blue);

  for (int i = 0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(
      i,
      pixels.Color(red, green, blue)
    );
  }

  pixels.show();
}

// 특정 LED 하나의 색상 설정
void setOnePixel(
  int pixelNumber,
  int red,
  int green,
  int blue
) {
  if (pixelNumber < 0 || pixelNumber >= NUMPIXELS) {
    Serial.println("잘못된 LED 번호");
    return;
  }

  red = limitColor(red);
  green = limitColor(green);
  blue = limitColor(blue);

  pixels.setPixelColor(
    pixelNumber,
    pixels.Color(red, green, blue)
  );

  pixels.show();
}

// 앞에서부터 지정한 개수만큼 켜기
void setPixelCount(
  int count,
  int red,
  int green,
  int blue
) {
  count = constrain(count, 0, NUMPIXELS);

  red = limitColor(red);
  green = limitColor(green);
  blue = limitColor(blue);

  for (int i = 0; i < NUMPIXELS; i++) {
    if (i < count) {
      pixels.setPixelColor(
        i,
        pixels.Color(red, green, blue)
      );
    } else {
      pixels.setPixelColor(
        i,
        pixels.Color(0, 0, 0)
      );
    }
  }

  pixels.show();
}

// 시작 번호부터 끝 번호까지 색상 설정
void setPixelRange(
  int startPixel,
  int endPixel,
  int red,
  int green,
  int blue
) {
  if (
    startPixel < 0 ||
    endPixel >= NUMPIXELS ||
    startPixel > endPixel
  ) {
    Serial.println("잘못된 LED 범위");
    return;
  }

  red = limitColor(red);
  green = limitColor(green);
  blue = limitColor(blue);

  for (int i = startPixel; i <= endPixel; i++) {
    pixels.setPixelColor(
      i,
      pixels.Color(red, green, blue)
    );
  }

  pixels.show();
}

// BLE Write 시 자동 실행
class MyWriteCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) override {
    String command = pCharacteristic->getValue();

    if (command.length() == 0) {
      return;
    }

    command.trim();
    command.toUpperCase();

    Serial.print("수신 명령: ");
    Serial.println(command);

    int red;
    int green;
    int blue;

    /*
      명령 형식:
      COLOR R G B
    */
    if (
      sscanf(
        command.c_str(),
        "COLOR %d %d %d",
        &red,
        &green,
        &blue
      ) == 3
    ) {
      setAllColor(red, green, blue);

      Serial.print("전체 색상: ");
      Serial.print(red);
      Serial.print(", ");
      Serial.print(green);
      Serial.print(", ");
      Serial.println(blue);

      return;
    }

    /*
      명령 형식:
      PIXEL 번호 R G B
    */
    int pixelNumber;

    if (
      sscanf(
        command.c_str(),
        "PIXEL %d %d %d %d",
        &pixelNumber,
        &red,
        &green,
        &blue
      ) == 4
    ) {
      setOnePixel(
        pixelNumber,
        red,
        green,
        blue
      );

      Serial.print("LED 번호: ");
      Serial.println(pixelNumber);

      return;
    }

    /*
      명령 형식:
      COUNT 개수 R G B
    */
    int count;

    if (
      sscanf(
        command.c_str(),
        "COUNT %d %d %d %d",
        &count,
        &red,
        &green,
        &blue
      ) == 4
    ) {
      setPixelCount(
        count,
        red,
        green,
        blue
      );

      Serial.print("켜진 LED 개수: ");
      Serial.println(count);

      return;
    }

    /*
      명령 형식:
      RANGE 시작번호 끝번호 R G B
    */
    int startPixel;
    int endPixel;

    if (
      sscanf(
        command.c_str(),
        "RANGE %d %d %d %d %d",
        &startPixel,
        &endPixel,
        &red,
        &green,
        &blue
      ) == 5
    ) {
      setPixelRange(
        startPixel,
        endPixel,
        red,
        green,
        blue
      );

      Serial.print("LED 범위: ");
      Serial.print(startPixel);
      Serial.print(" ~ ");
      Serial.println(endPixel);

      return;
    }

    /*
      명령 형식:
      BRIGHTNESS 밝기
    */
    int brightness;

    if (
      sscanf(
        command.c_str(),
        "BRIGHTNESS %d",
        &brightness
      ) == 1
    ) {
      currentBrightness =
        constrain(brightness, 0, 255);

      pixels.setBrightness(currentBrightness);
      pixels.show();

      Serial.print("밝기: ");
      Serial.println(currentBrightness);

      return;
    }

    // 기본 색상 명령
    if (command == "RED") {
      setAllColor(255, 0, 0);
    }
    else if (command == "GREEN") {
      setAllColor(0, 255, 0);
    }
    else if (command == "BLUE") {
      setAllColor(0, 0, 255);
    }
    else if (command == "WHITE") {
      setAllColor(255, 255, 255);
    }
    else if (command == "YELLOW") {
      setAllColor(255, 255, 0);
    }
    else if (command == "PURPLE") {
      setAllColor(255, 0, 255);
    }
    else if (command == "OFF") {
      setAllColor(0, 0, 0);
    }
    else {
      Serial.println("알 수 없는 명령");
      Serial.println("사용 가능한 명령:");
      Serial.println("COLOR R G B");
      Serial.println("PIXEL 번호 R G B");
      Serial.println("COUNT 개수 R G B");
      Serial.println("RANGE 시작 끝 R G B");
      Serial.println("BRIGHTNESS 값");
      Serial.println("RED, GREEN, BLUE, OFF");
    }
  }
};

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    Serial.println("스마트폰 연결됨");
  }

  void onDisconnect(BLEServer* pServer) override {
    Serial.println("스마트폰 연결 해제");
    delay(500);
    pServer->startAdvertising();
    Serial.println("Advertising 재시작");
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);

  // NeoPixel 초기화
  pixels.begin();
  pixels.clear();
  pixels.setBrightness(currentBrightness);
  pixels.show();

  // BLE 초기화
  BLEDevice::init("ESP32_NEOPIXEL_CONTROL");

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // 스마트폰에서 명령을 쓰는 Characteristic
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
  pAdvertising->start();

  Serial.println("BLE NeoPixel 제어 준비 완료");
  Serial.println("장치명: ESP32_NEOPIXEL_CONTROL");
}

void loop() {
  // 스마트폰에서 값을 쓸 때 onWrite()가 자동 실행됨
  delay(1000);
}