#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// ========================================
// LCD 설정
// ========================================

#define LCD_ADDRESS 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

#define I2C_SDA 21
#define I2C_SCL 22

LiquidCrystal_I2C lcd(
  LCD_ADDRESS,
  LCD_COLUMNS,
  LCD_ROWS
);

// ========================================
// BLE 설정
// ========================================

#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define WRITE_CHAR_UUID "abcd1234-1234-1234-1234-abcdef123457"

BLEServer* pServer = nullptr;
BLECharacteristic* pWriteCharacteristic = nullptr;


// ========================================
// LCD 한 줄 출력 함수
// ========================================

void printLCDLine(int row, String text) {
  // 사용할 수 있는 LCD 행인지 확인
  if (row < 0 || row >= LCD_ROWS) {
    return;
  }

  // 16글자를 초과하면 잘라냄
  if (text.length() > LCD_COLUMNS) {
    text = text.substring(0, LCD_COLUMNS);
  }

  // 기존 문자열 지우기
  lcd.setCursor(0, row);
  lcd.print("                ");

  // 새로운 문자열 출력
  lcd.setCursor(0, row);
  lcd.print(text);
}


// ========================================
// BLE 서버 연결 상태 콜백
// ========================================

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    Serial.println("BLE client connected");

    printLCDLine(0, "BLE Connected");
    printLCDLine(1, "Send text");
  }

  void onDisconnect(BLEServer* pServer) override {
    Serial.println("BLE client disconnected");

    printLCDLine(0, "Disconnected");
    printLCDLine(1, "Waiting...");

    delay(500);

    // 연결이 끊긴 후 Advertising 다시 시작
    pServer->startAdvertising();

    Serial.println("Advertising restarted");
  }
};


// ========================================
// BLE Write 콜백
// ========================================

class MyWriteCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) override {
    // ESP32 Core 3.3.11에서는 String으로 받음
    String receivedText = pCharacteristic->getValue();

    // 데이터가 없으면 종료
    if (receivedText.length() == 0) {
      return;
    }

    // 문자열 앞뒤의 공백과 줄바꿈 제거
    receivedText.trim();

    Serial.print("Received text: ");
    Serial.println(receivedText);

    // 첫 번째 줄에 표시할 문자열 범위 계산
    int firstEnd = min(
      LCD_COLUMNS,
      (int)receivedText.length()
    );

    String firstLine = receivedText.substring(
      0,
      firstEnd
    );

    printLCDLine(0, firstLine);

    // 16글자를 초과하면 두 번째 줄에 표시
    if (receivedText.length() > LCD_COLUMNS) {
      int secondEnd = min(
        LCD_COLUMNS * LCD_ROWS,
        (int)receivedText.length()
      );

      String secondLine = receivedText.substring(
        LCD_COLUMNS,
        secondEnd
      );

      printLCDLine(1, secondLine);
    } else {
      // 두 번째 줄을 비움
      printLCDLine(1, "");
    }

    // Characteristic의 현재값도 수신한 문자열로 갱신
    pCharacteristic->setValue(receivedText.c_str());

    Serial.println("Text displayed on LCD");
  }
};


// ========================================
// 초기 설정
// ========================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  // ----------------------------------------
  // I2C 및 LCD 초기화
  // ----------------------------------------

  Wire.begin(I2C_SDA, I2C_SCL);

  // 현재 설치된 LCD 라이브러리는
  // 인수 없는 begin()을 사용함
  lcd.begin();

  lcd.backlight();
  lcd.clear();

  printLCDLine(0, "ESP32 BLE LCD");
  printLCDLine(1, "Starting...");

  delay(1500);

  // ----------------------------------------
  // BLE 초기화
  // ----------------------------------------

  BLEDevice::init("ESP32_LCD_DISPLAY");

  // BLE 서버 생성
  pServer = BLEDevice::createServer();

  // 연결 및 연결 해제 콜백 등록
  pServer->setCallbacks(
    new MyServerCallbacks()
  );

  // BLE 서비스 생성
  BLEService* pService =
    pServer->createService(SERVICE_UUID);

  // ----------------------------------------
  // Write Characteristic 생성
  // ----------------------------------------

  pWriteCharacteristic =
    pService->createCharacteristic(
      WRITE_CHAR_UUID,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR
    );

  // 스마트폰에서 문자열을 쓸 때 실행할 콜백 등록
  pWriteCharacteristic->setCallbacks(
    new MyWriteCallbacks()
  );

  // Characteristic 초기값
  pWriteCharacteristic->setValue("LCD READY");

  // BLE 서비스 시작
  pService->start();

  // ----------------------------------------
  // BLE Advertising 시작
  // ----------------------------------------

  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  // 준비 완료 표시
  printLCDLine(0, "BLE LCD Ready");
  printLCDLine(1, "Waiting...");

  Serial.println("BLE LCD server started");
  Serial.println("Device: ESP32_LCD_DISPLAY");
  Serial.println("Waiting for smartphone");
}


// ========================================
// 반복 실행
// ========================================

void loop() {
  // 스마트폰에서 Characteristic에 값을 Write하면
  // MyWriteCallbacks의 onWrite()가 자동으로 실행됨
  delay(1000);
}