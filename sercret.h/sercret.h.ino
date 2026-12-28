#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <DHT.h>

// FirebaseClient.h보다 먼저 정의
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <FirebaseClient.h>
#include "secrets.h"

// ==================================================
// DHT11 설정
// ==================================================

#define DHT_PIN 15
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

// ==================================================
// 임계 온도 설정
// ==================================================

const float HIGH_TEMP_THRESHOLD = 30.0;

// 현재 경고 상태
bool highTempAlertActive = false;

// ==================================================
// Firebase 객체
// ==================================================

UserAuth user_auth(
  API_KEY,
  USER_EMAIL,
  USER_PASS
);

FirebaseApp app;
WiFiClientSecure ssl_client;

using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);

RealtimeDatabase Database;

// Firebase 결과 처리 함수
void processData(AsyncResult& aResult);

// ==================================================
// 측정 주기
// ==================================================

unsigned long previousMeasureTime = 0;

const unsigned long MEASURE_INTERVAL = 2000;

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("===========================");
  Serial.println("DHT11 High Temp Alert");
  Serial.println("===========================");

  // DHT11 초기화
  dht.begin();

  // ------------------------------------------------
  // Wi-Fi 연결
  // ------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASS
  );

  Serial.print("Connecting to Wi-Fi");

  unsigned long wifiStartTime = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - wifiStartTime < 20000
  ) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi connection failed");

    Serial.println(
      "Check SSID, password, and 2.4 GHz."
    );

    return;
  }

  Serial.println("Wi-Fi connected");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // ------------------------------------------------
  // Firebase 초기화
  // ------------------------------------------------

  // 실습용 인증서 검사 생략
  ssl_client.setInsecure();

  initializeApp(
    aClient,
    app,
    getAuth(user_auth),
    processData,
    "auth"
  );

  app.getApp<RealtimeDatabase>(
    Database
  );

  Database.url(DATABASE_URL);

  Serial.println(
    "Firebase initialization started"
  );

  Serial.println(
    "Temperature path: /sensor/temperature"
  );

  Serial.println(
    "Humidity path: /sensor/humidity"
  );

  Serial.println(
    "Alert path: /alert"
  );

  Serial.print("High temperature threshold: ");
  Serial.print(HIGH_TEMP_THRESHOLD, 1);
  Serial.println(" C");
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  // Firebase의 비동기 작업을 위해 항상 호출
  app.loop();

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!app.ready()) {
    return;
  }

  // DHT11은 2초 간격으로 측정
  if (
    millis() - previousMeasureTime >=
    MEASURE_INTERVAL
  ) {
    previousMeasureTime = millis();

    float temperature =
      dht.readTemperature();

    float humidity =
      dht.readHumidity();

    // DHT11 읽기 실패 확인
    if (
      isnan(temperature) ||
      isnan(humidity)
    ) {
      Serial.println("DHT11 read failed");
      return;
    }

    // ------------------------------------------------
    // 온도와 습도 Firebase 업로드
    // ------------------------------------------------

    Database.set<float>(
      aClient,
      "/sensor/temperature",
      temperature,
      processData,
      "set_temperature"
    );

    Database.set<float>(
      aClient,
      "/sensor/humidity",
      humidity,
      processData,
      "set_humidity"
    );

    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.print(" C, Humidity: ");
    Serial.print(humidity, 1);
    Serial.println(" %");

    // ------------------------------------------------
    // 30°C 이상이면 고온 경고
    // ------------------------------------------------

    if (
      temperature >=
      HIGH_TEMP_THRESHOLD
    ) {
      // 경고 상태로 처음 바뀔 때만 기록
      if (!highTempAlertActive) {
        highTempAlertActive = true;

        Database.set<String>(
          aClient,
          "/alert",
          "HIGH_TEMP",
          processData,
          "set_alert"
        );

        Serial.println(
          "WARNING: HIGH TEMPERATURE"
        );

        Serial.println(
          "/alert = HIGH_TEMP"
        );
      }
    }

    // ------------------------------------------------
    // 30°C 미만이면 정상 상태
    // ------------------------------------------------

    else {
      // 고온 상태에서 정상으로 돌아올 때만 기록
      if (highTempAlertActive) {
        highTempAlertActive = false;

        Database.set<String>(
          aClient,
          "/alert",
          "NORMAL",
          processData,
          "reset_alert"
        );

        Serial.println(
          "Temperature returned to normal"
        );

        Serial.println(
          "/alert = NORMAL"
        );
      }
    }
  }
}

// ==================================================
// Firebase 결과 처리
// ==================================================

void processData(AsyncResult& aResult) {
  if (!aResult.isResult()) {
    return;
  }

  // Firebase 오류 처리
  if (aResult.isError()) {
    Serial.print("Firebase error: ");

    Serial.println(
      aResult.error().message()
    );

    return;
  }

  if (!aResult.available()) {
    return;
  }

  String requestId =
    aResult.uid().c_str();

  if (requestId == "set_temperature") {
    Serial.println(
      "Temperature upload completed"
    );
  }

  else if (requestId == "set_humidity") {
    Serial.println(
      "Humidity upload completed"
    );
  }

  else if (requestId == "set_alert") {
    Serial.println(
      "High temperature alert uploaded"
    );
  }

  else if (requestId == "reset_alert") {
    Serial.println(
      "Temperature alert cleared"
    );
  }
}