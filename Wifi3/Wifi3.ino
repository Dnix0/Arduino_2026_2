#include <WiFi.h>

// ==================================================
// Wi-Fi 설정
// ==================================================

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// ==================================================
// TCP 서버 및 LED 설정
// ==================================================

#define TCP_PORT 12345
#define LED_PIN 2

// 일반 외부 LED 및 일반적인 ESP32 내장 LED 기준
#define LED_ON_LEVEL HIGH
#define LED_OFF_LEVEL LOW

WiFiServer server(TCP_PORT);

// 현재 접속한 클라이언트
WiFiClient client;

// ==================================================
// Wi-Fi 연결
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
      "Check SSID, password, and 2.4 GHz."
    );

    return false;
  }

  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("Gateway: ");
  Serial.println(WiFi.gatewayIP());

  Serial.print("TCP port: ");
  Serial.println(TCP_PORT);

  return true;
}

// ==================================================
// LED 제어
// ==================================================

void turnLedOn() {
  digitalWrite(
    LED_PIN,
    LED_ON_LEVEL
  );
}

void turnLedOff() {
  digitalWrite(
    LED_PIN,
    LED_OFF_LEVEL
  );
}

// ==================================================
// 명령 처리
// ==================================================

void processCommand(
  WiFiClient& connectedClient,
  String command
) {
  command.trim();
  command.toUpperCase();

  Serial.print("Received: [");
  Serial.print(command);
  Serial.println("]");

  if (command == "ON") {
    turnLedOn();

    connectedClient.println("LED ON");

    Serial.println("LED: ON");
  }

  else if (command == "OFF") {
    turnLedOff();

    connectedClient.println("LED OFF");

    Serial.println("LED: OFF");
  }

  else if (command == "STATUS") {
    int ledState =
      digitalRead(LED_PIN);

    if (ledState == LED_ON_LEVEL) {
      connectedClient.println("LED ON");
    } else {
      connectedClient.println("LED OFF");
    }
  }

  else {
    connectedClient.println(
      "Invalid Command"
    );

    Serial.println(
      "Use ON, OFF, or STATUS"
    );
  }
}

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);
  turnLedOff();

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 3: TCP Server");
  Serial.println("========================");

  if (!connectWiFi()) {
    return;
  }

  // TCP 서버 시작
  server.begin();

  // 끊어진 클라이언트 정리
  server.setNoDelay(true);

  Serial.println(
    "TCP server started"
  );

  Serial.println(
    "Waiting for Python client..."
  );

  Serial.println();
  Serial.println(
    "Copy the ESP32 IP into tcp_led_client.py"
  );
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  // Wi-Fi 연결 확인
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");

    delay(1000);
    return;
  }

  // 연결된 클라이언트가 없는 경우
  if (
    !client ||
    !client.connected()
  ) {
    WiFiClient newClient =
      server.available();

    if (newClient) {
      client = newClient;

      Serial.print("Client connected: ");
      Serial.println(
        client.remoteIP()
      );

      client.println(
        "ESP32 TCP server ready"
      );

      client.println(
        "Commands: ON, OFF, STATUS"
      );
    }

    delay(10);
    return;
  }

  // 클라이언트 데이터 수신
  if (client.available()) {
    String command =
      client.readStringUntil('\n');

    processCommand(
      client,
      command
    );
  }

  // 연결 해제 확인
  if (!client.connected()) {
    Serial.println(
      "Client disconnected"
    );

    client.stop();

    Serial.println(
      "Waiting for Python client..."
    );
  }

  delay(10);
}