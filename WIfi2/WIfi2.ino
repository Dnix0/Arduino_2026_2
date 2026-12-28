#include <WiFi.h>

// ==================================================
// Wi-Fi 설정
// ==================================================

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"


// ==================================================
// Python TCP 서버 설정
// ==================================================

// ipconfig에서 확인한 PC의 IPv4 주소
#define SERVER_IP "172.20.10.2"

// Python 서버와 같은 포트
#define SERVER_PORT 12345

WiFiClient client;

// 전송 횟수
unsigned long messageCount = 0;

// 재연결 시도 시간
unsigned long previousReconnectTime = 0;
const unsigned long RECONNECT_INTERVAL = 3000;

// 메시지 전송 시간
unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

// ==================================================
// Wi-Fi 연결 함수
// ==================================================

bool connectWiFi() {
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
    Serial.println(
      "Check SSID, password and 2.4 GHz."
    );

    return false;
  }

  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("Server IP: ");
  Serial.println(SERVER_IP);

  Serial.print("Server port: ");
  Serial.println(SERVER_PORT);

  return true;
}

// ==================================================
// TCP 서버 연결 함수
// ==================================================

bool connectToServer() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(
      "Cannot connect: Wi-Fi disconnected"
    );

    return false;
  }

  // 이전 연결 정리
  if (client) {
    client.stop();
  }

  Serial.print("Connecting to TCP server ");

  Serial.print(SERVER_IP);
  Serial.print(":");
  Serial.print(SERVER_PORT);
  Serial.println(" ...");

  if (
    client.connect(
      SERVER_IP,
      SERVER_PORT
    )
  ) {
    Serial.println("Connected to Server!");

    return true;
  }

  Serial.println("Connection Failed!");

  return false;
}

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 2: TCP Client");
  Serial.println("========================");

  if (!connectWiFi()) {
    return;
  }

  // Python 서버에 최초 연결
  connectToServer();
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  unsigned long currentTime = millis();

  // ------------------------------------------------
  // Wi-Fi 연결 확인
  // ------------------------------------------------

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");

    client.stop();

    delay(1000);
    return;
  }

  // ------------------------------------------------
  // TCP 연결이 끊긴 경우 재연결
  // ------------------------------------------------

  if (!client.connected()) {
    if (
      currentTime - previousReconnectTime >=
      RECONNECT_INTERVAL
    ) {
      previousReconnectTime = currentTime;

      Serial.println(
        "Disconnected from server"
      );

      connectToServer();
    }

    delay(10);
    return;
  }

  // ------------------------------------------------
  // 1초마다 Hello TCP 전송
  // ------------------------------------------------

  if (
    currentTime - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime = currentTime;

    messageCount++;

    // println()으로 줄바꿈까지 전송
    client.println("Hello TCP");

    Serial.print("Send #");
    Serial.print(messageCount);
    Serial.println(": Hello TCP");
  }

  delay(10);
}