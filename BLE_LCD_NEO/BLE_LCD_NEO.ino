#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

#include <Adafruit_NeoPixel.h>

// ==================================================
// 핀 설정
// ==================================================

#define TRIG_PIN 5
#define ECHO_PIN 18

#define BUZZER_PIN 16

#define NEOPIXEL_PIN 27
#define NUM_PIXELS 8

#define I2C_SDA 21
#define I2C_SCL 22

// ==================================================
// 부저 동작 레벨
// Active-Low 부저 모듈 기준
// ==================================================

#define BUZZER_ON_LEVEL LOW
#define BUZZER_OFF_LEVEL HIGH

// 부저 동작이 반대라면 위의 두 줄을 아래처럼 변경
//
// #define BUZZER_ON_LEVEL HIGH
// #define BUZZER_OFF_LEVEL LOW

// ==================================================
// LCD 설정
// ==================================================

#define LCD_ADDRESS 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

LiquidCrystal_I2C lcd(
  LCD_ADDRESS,
  LCD_COLUMNS,
  LCD_ROWS
);

// ==================================================
// NeoPixel 설정
// ==================================================

#define NEOPIXEL_BRIGHTNESS 50

Adafruit_NeoPixel pixels(
  NUM_PIXELS,
  NEOPIXEL_PIN,
  NEO_GRB + NEO_KHZ800
);

// ==================================================
// BLE 설정
// ==================================================

#define SERVICE_UUID \
  "12345678-1234-1234-1234-1234567890ab"

#define WRITE_CHAR_UUID \
  "abcd1234-1234-1234-1234-abcdef123457"

BLEServer* pServer = nullptr;

BLECharacteristic* pWriteCharacteristic =
  nullptr;

// ==================================================
// 경계장치 설정
// ==================================================

const float ALERT_DISTANCE_CM = 20.0;

volatile bool systemActive = false;

bool alarmActive = false;
bool deviceConnected = false;

unsigned long previousMeasureTime = 0;

const unsigned long MEASURE_INTERVAL = 300;

// ==================================================
// LCD 출력 함수
// ==================================================

void printLCDLine(int row, String text) {
  if (row < 0 || row >= LCD_ROWS) {
    return;
  }

  if (text.length() > LCD_COLUMNS) {
    text = text.substring(
      0,
      LCD_COLUMNS
    );
  }

  // 기존 문자열 삭제
  lcd.setCursor(0, row);
  lcd.print("                ");

  // 새 문자열 출력
  lcd.setCursor(0, row);
  lcd.print(text);
}

// ==================================================
// NeoPixel 제어 함수
// ==================================================

void setAllPixels(
  uint8_t red,
  uint8_t green,
  uint8_t blue
) {
  for (int i = 0; i < NUM_PIXELS; i++) {
    pixels.setPixelColor(
      i,
      pixels.Color(
        red,
        green,
        blue
      )
    );
  }

  pixels.show();
}

// ==================================================
// 부저 제어 함수
// ==================================================

void buzzerOn() {
  digitalWrite(
    BUZZER_PIN,
    BUZZER_ON_LEVEL
  );
}

void buzzerOff() {
  digitalWrite(
    BUZZER_PIN,
    BUZZER_OFF_LEVEL
  );
}

// ==================================================
// 초음파 거리 측정 함수
// ==================================================

float measureDistanceCm() {
  // Trigger 초기화
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  // 10us Trigger 신호 발생
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Echo 신호 측정
  unsigned long duration = pulseIn(
    ECHO_PIN,
    HIGH,
    60000
  );

  Serial.print("Echo duration: ");
  Serial.print(duration);
  Serial.println(" us");

  // 제한 시간 내 Echo를 받지 못함
  if (duration == 0) {
    return -1.0;
  }

  float distanceCm =
    duration * 0.0343 / 2.0;

  // 유효 범위 검사
  if (
    distanceCm < 2.0 ||
    distanceCm > 400.0
  ) {
    return -1.0;
  }

  return distanceCm;
}

// ==================================================
// 비활성 상태
// NeoPixel 파란색, 부저 OFF
// ==================================================

void showInactiveState() {
  alarmActive = false;

  buzzerOff();

  setAllPixels(
    0,
    0,
    255
  );

  printLCDLine(
    0,
    "SYSTEM INACTIVE"
  );

  printLCDLine(
    1,
    "Send ACTIVE"
  );
}

// ==================================================
// 활성 정상 상태
// NeoPixel 초록색, 부저 OFF
// ==================================================

void showActiveState(
  float distanceCm
) {
  alarmActive = false;

  buzzerOff();

  setAllPixels(
    0,
    255,
    0
  );

  printLCDLine(
    0,
    "SYSTEM ACTIVE"
  );

  String distanceText =
    "Dist:" +
    String(distanceCm, 1) +
    " cm";

  printLCDLine(
    1,
    distanceText
  );
}

// ==================================================
// 침입 경보 상태
// NeoPixel 빨간색, 부저 ON
// ==================================================

void showAlarmState(
  float distanceCm
) {
  alarmActive = true;

  buzzerOn();

  setAllPixels(
    255,
    0,
    0
  );

  printLCDLine(
    0,
    "!! WARNING !!"
  );

  String distanceText =
    "Object:" +
    String(distanceCm, 1) +
    "cm";

  printLCDLine(
    1,
    distanceText
  );
}

// ==================================================
// 초음파 센서 오류 상태
// NeoPixel 노란색, 부저 OFF
// ==================================================

void showSensorErrorState() {
  alarmActive = false;

  buzzerOff();

  setAllPixels(
    255,
    100,
    0
  );

  printLCDLine(
    0,
    "SENSOR ERROR"
  );

  printLCDLine(
    1,
    "Check HC-SR04"
  );
}

// ==================================================
// BLE 연결 상태 콜백
// ==================================================

class MyServerCallbacks
  : public BLEServerCallbacks {

  void onConnect(
    BLEServer* pServer
  ) override {
    deviceConnected = true;

    Serial.println(
      "BLE client connected"
    );
  }

  void onDisconnect(
    BLEServer* pServer
  ) override {
    deviceConnected = false;

    Serial.println(
      "BLE client disconnected"
    );

    delay(500);

    pServer->startAdvertising();

    Serial.println(
      "Advertising restarted"
    );
  }
};

// ==================================================
// BLE Write 콜백
// ==================================================

class MyWriteCallbacks
  : public BLECharacteristicCallbacks {

  void onWrite(
    BLECharacteristic* pCharacteristic
  ) override {
    String command =
      pCharacteristic->getValue();

    Serial.print("Received length: ");
    Serial.println(command.length());

    Serial.print(
      "Received raw command: ["
    );

    Serial.print(command);
    Serial.println("]");

    if (command.length() == 0) {
      Serial.println("Empty command");
      return;
    }

    // 공백 및 줄바꿈 제거
    command.trim();

    // 대소문자 구분 제거
    command.toUpperCase();

    Serial.print(
      "Processed command: ["
    );

    Serial.print(command);
    Serial.println("]");

    // ----------------------------------------
    // 시스템 활성화
    // ----------------------------------------

    if (
      command == "ACTIVE" ||
      command == "ACTIVATE" ||
      command == "ON"
    ) {
      systemActive = true;
      alarmActive = false;

      previousMeasureTime = 0;

      buzzerOff();

      setAllPixels(
        0,
        255,
        0
      );

      printLCDLine(
        0,
        "SYSTEM ACTIVE"
      );

      printLCDLine(
        1,
        "Monitoring..."
      );

      pCharacteristic->setValue(
        "ACTIVE"
      );

      Serial.println(
        "Security system activated"
      );
    }

    // ----------------------------------------
    // 시스템 비활성화
    // ----------------------------------------

    else if (
      command == "INACTIVE" ||
      command == "DEACTIVATE" ||
      command == "OFF"
    ) {
      systemActive = false;
      alarmActive = false;

      // 경보 중이어도 부저 즉시 끄기
      buzzerOff();

      showInactiveState();

      pCharacteristic->setValue(
        "INACTIVE"
      );

      Serial.println(
        "Security system deactivated"
      );
    }

    // ----------------------------------------
    // 잘못된 명령
    // ----------------------------------------

    else {
      buzzerOff();

      printLCDLine(
        0,
        "UNKNOWN COMMAND"
      );

      printLCDLine(
        1,
        "ON / OFF"
      );

      Serial.println(
        "Unknown command"
      );

      Serial.println(
        "Use ON, OFF, ACTIVE or INACTIVE"
      );
    }
  }
};

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  // ----------------------------------------
  // GPIO 초기화
  // ----------------------------------------

  pinMode(
    TRIG_PIN,
    OUTPUT
  );

  pinMode(
    ECHO_PIN,
    INPUT
  );

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );

  digitalWrite(
    TRIG_PIN,
    LOW
  );

  // Active-Low 부저를 꺼진 상태로 시작
  digitalWrite(
    BUZZER_PIN,
    BUZZER_OFF_LEVEL
  );

  Serial.println(
    "Buzzer initialized: OFF"
  );

  // ----------------------------------------
  // NeoPixel 초기화
  // ----------------------------------------

  pixels.begin();
  pixels.clear();

  pixels.setBrightness(
    NEOPIXEL_BRIGHTNESS
  );

  pixels.show();

  // ----------------------------------------
  // LCD 초기화
  // ----------------------------------------

  Wire.begin(
    I2C_SDA,
    I2C_SCL
  );

  // 설치된 LCD 라이브러리는
  // 인수 없는 begin() 사용
  lcd.begin();

  lcd.backlight();
  lcd.clear();

  printLCDLine(
    0,
    "REMOTE SECURITY"
  );

  printLCDLine(
    1,
    "Starting..."
  );

  delay(1500);

  // ----------------------------------------
  // BLE 초기화
  // ----------------------------------------

  BLEDevice::init(
    "ESP32_SECURITY"
  );

  pServer =
    BLEDevice::createServer();

  pServer->setCallbacks(
    new MyServerCallbacks()
  );

  // BLE 서비스 생성
  BLEService* pService =
    pServer->createService(
      SERVICE_UUID
    );

  // Write Characteristic 생성
  pWriteCharacteristic =
    pService->createCharacteristic(
      WRITE_CHAR_UUID,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR
    );

  // Write 콜백 등록
  pWriteCharacteristic->setCallbacks(
    new MyWriteCallbacks()
  );

  // 초기값
  pWriteCharacteristic->setValue(
    "INACTIVE"
  );

  // BLE 서비스 시작
  pService->start();

  // ----------------------------------------
  // BLE Advertising 시작
  // ----------------------------------------

  BLEAdvertising* pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(
    SERVICE_UUID
  );

  pAdvertising->setScanResponse(
    true
  );

  pAdvertising->start();

  // 초기 상태는 비활성화
  showInactiveState();

  Serial.println(
    "Remote security system ready"
  );

  Serial.println(
    "BLE device: ESP32_SECURITY"
  );

  Serial.println(
    "Commands: ON, OFF, ACTIVE, INACTIVE"
  );
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  unsigned long currentTime =
    millis();

  // 시스템 비활성 상태
  if (!systemActive) {
    // 안전을 위해 부저를 계속 OFF로 유지
    buzzerOff();

    delay(20);
    return;
  }

  // 일정 주기마다 거리 측정
  if (
    currentTime -
    previousMeasureTime >=
    MEASURE_INTERVAL
  ) {
    previousMeasureTime =
      currentTime;

    float distanceCm =
      measureDistanceCm();

    // ----------------------------------------
    // 센서 측정 실패
    // ----------------------------------------

    if (distanceCm < 0) {
      Serial.println(
        "Distance measurement failed"
      );

      showSensorErrorState();
    }

    // ----------------------------------------
    // 경계 거리 이내
    // ----------------------------------------

    else if (
      distanceCm <=
      ALERT_DISTANCE_CM
    ) {
      Serial.print("Distance: ");
      Serial.print(distanceCm, 1);
      Serial.println(" cm");

      showAlarmState(
        distanceCm
      );

      Serial.println(
        "WARNING: Object detected"
      );
    }

    // ----------------------------------------
    // 정상 감시 상태
    // ----------------------------------------

    else {
      Serial.print("Distance: ");
      Serial.print(distanceCm, 1);
      Serial.println(" cm");

      showActiveState(
        distanceCm
      );
    }
  }

  delay(10);
}