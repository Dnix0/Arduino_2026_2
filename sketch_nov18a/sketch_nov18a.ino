#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ==================================================
// 사용자 설정
// ==================================================

// 현재 ESP32가 연결할 Wi-Fi
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// Mosquitto가 실행 중인 PC의 Wi-Fi IPv4
const char* BROKER_IP = "172.20.10.3";

// MQTT 포트
const int BROKER_PORT = 1883;

// 조 번호
const int TEAM = 2;

// ==================================================
// 센서 설정
// ==================================================

#define DHT_PIN 4
#define DHT_TYPE DHT11
#define LDR_PIN 34

DHT dht(DHT_PIN, DHT_TYPE);

// ==================================================
// Wi-Fi 및 MQTT 객체
// ==================================================

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// MQTT Client ID와 Topic
char clientId[40];
char topicSensor[48];

// 센서 전송 주기
unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 5000;

// ==================================================
// Wi-Fi 연결
// ==================================================

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASS
  );

  Serial.print("Wi-Fi 연결 중");

  unsigned long startTime = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startTime < 20000
  ) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi 연결 성공");

    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());

    Serial.print("Broker IP: ");
    Serial.println(BROKER_IP);
  }
  else {
    Serial.println("Wi-Fi 연결 실패");
  }
}

// ==================================================
// MQTT 연결
// ==================================================

void connectMqtt() {
  while (
    WiFi.status() == WL_CONNECTED &&
    !mqtt.connected()
  ) {
    Serial.print("MQTT 브로커 접속 중... ");

    if (mqtt.connect(clientId)) {
      Serial.println("성공");

      Serial.print("Client ID: ");
      Serial.println(clientId);

      Serial.print("발행 Topic: ");
      Serial.println(topicSensor);
    }
    else {
      Serial.print("실패, 상태 코드 = ");
      Serial.println(mqtt.state());

      delay(2000);
    }
  }
}

// ==================================================
// 초기화
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("==========================");
  Serial.println("MQTT Sensor Publisher");
  Serial.println("==========================");

  pinMode(LDR_PIN, INPUT);

  dht.begin();

  // 고유한 MQTT Client ID
  snprintf(
    clientId,
    sizeof(clientId),
    "esp32-sensor-team%d",
    TEAM
  );

  // Node-RED와 동일하게 사용할 센서 Topic
  snprintf(
    topicSensor,
    sizeof(topicSensor),
    "iotclass/team%d/sensor",
    TEAM
  );

  connectWiFi();

  mqtt.setServer(
    BROKER_IP,
    BROKER_PORT
  );
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  // Wi-Fi 재연결
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();

    delay(1000);
    return;
  }

  // MQTT 재연결
  if (!mqtt.connected()) {
    connectMqtt();
  }

  // MQTT 연결 유지
  mqtt.loop();

  // 5초마다 센서값 전송
  if (
    mqtt.connected() &&
    millis() - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime = millis();

    float temperature =
      dht.readTemperature();

    float humidity =
      dht.readHumidity();

    int light =
      analogRead(LDR_PIN);

    // DHT11 읽기 실패 확인
    if (
      isnan(temperature) ||
      isnan(humidity)
    ) {
      Serial.println(
        "DHT11 읽기 실패: 배선과 GPIO4 확인"
      );

      return;
    }

    // JSON 메시지 생성
    char message[96];

    snprintf(
      message,
      sizeof(message),
      "{\"temp\":%.1f,\"humi\":%.1f,\"ldr\":%d}",
      temperature,
      humidity,
      light
    );

    // MQTT 발행
    bool publishResult =
      mqtt.publish(
        topicSensor,
        message
      );

    Serial.print("발행: ");
    Serial.print(topicSensor);
    Serial.print(" = ");
    Serial.println(message);

    if (publishResult) {
      Serial.println("MQTT 발행 성공");
    }
    else {
      Serial.println("MQTT 발행 실패");
    }
  }

  delay(10);
}