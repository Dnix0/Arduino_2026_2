#include <WiFi.h>

// ==================================================
// Wi-Fi 설정
// ==================================================

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// ==================================================
// Python TCP 서버 설정
// ==================================================

#define SERVER_IP "172.20.10.2"
#define SERVER_PORT 12345

WiFiClient client;

// 전송 번호
int packetCount = 1;

// 전송 완료 여부
bool transmissionFinished = false;

// 전송 주기
unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

// 재연결 주기
unsigned long previousReconnectTime = 0;
const unsigned long RECONNECT_INTERVAL = 3000;

// ==================================================
// TCP 서버 연결
// ==================================================

bool connectToServer() {
  client.stop();

  Serial.print("Connecting to TCP server ");
  Serial.print(SERVER_IP);
  Serial.print(":");
  Serial.print(SERVER_PORT);
  Serial.print(" ... ");

  if (
    client.connect(
      SERVER_IP,
      SERVER_PORT
    )
  ) {
    Serial.println("Connected!");

    return true;
  }

  Serial.println("Failed!");

  return false;
}

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);

  // 시리얼 모니터 연결 시간 확보
  delay(3000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 5: TCP Test");
  Serial.println("========================");

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASS
  );

  Serial.print("Connecting to Wi-Fi");

  unsigned long startTime = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startTime < 20000
  ) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi connection failed");
    return;
  }

  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("Server IP: ");
  Serial.println(SERVER_IP);

  Serial.print("TCP port: ");
  Serial.println(SERVER_PORT);

  connectToServer();
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  unsigned long currentTime =
    millis();

  // 10회 전송 완료
  if (transmissionFinished) {
    delay(100);
    return;
  }

  // Wi-Fi 연결 확인
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    delay(1000);
    return;
  }

  // TCP가 끊어졌으면 재연결
  if (!client.connected()) {
    if (
      currentTime - previousReconnectTime >=
      RECONNECT_INTERVAL
    ) {
      previousReconnectTime =
        currentTime;

      connectToServer();
    }

    delay(10);
    return;
  }

  // 1초마다 전송
  if (
    currentTime - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime =
      currentTime;

    char message[32];

    snprintf(
      message,
      sizeof(message),
      "Test Packet %d",
      packetCount
    );

    // TCP 문자열과 줄바꿈 전송
    size_t sentBytes =
      client.printf(
        "%s\n",
        message
      );

    Serial.print("TCP Send ");
    Serial.print(packetCount);
    Serial.print("/10: ");
    Serial.print(message);
    Serial.print(" | bytes: ");
    Serial.println(sentBytes);

    packetCount++;

    // 10회 전송 완료
    if (packetCount > 10) {
      transmissionFinished = true;

      Serial.println();
      Serial.println(
        "TCP transmission completed"
      );

      Serial.println(
        "Total send attempts: 10"
      );

      // 잠시 기다려 미전송 데이터가 전달될 시간 확보
      delay(500);

      client.stop();

      Serial.println(
        "TCP connection closed"
      );
    }
  }

  delay(10);
}