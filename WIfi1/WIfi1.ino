#include <WiFi.h>
#include <WiFiUdp.h>

// ==================================================
// Wi-Fi 설정
// ==================================================

// 실제 Wi-Fi 또는 핫스팟 정보로 변경
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// ==================================================
// PC 수신기 설정
// ==================================================

// ipconfig에서 확인한 PC의 IPv4 주소로 변경
#define PC_IP "172.23.83.195"

// Python UDP 수신 포트와 같아야 함
#define PC_PORT 12345

// UDP 통신 객체
WiFiUDP udp;

// 전송 횟수
unsigned long packetCount = 0;

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 1: UDP Client");
  Serial.println("========================");

  // ESP32를 Wi-Fi 클라이언트 모드로 설정
  WiFi.mode(WIFI_STA);

  // 기존 연결 초기화
  WiFi.disconnect(true);
  delay(1000);

  // Wi-Fi 연결 시작
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to Wi-Fi");

  unsigned long startTime = millis();

  // 최대 20초 동안 연결 시도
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

    return;
  }

  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("PC IP: ");
  Serial.println(PC_IP);

  Serial.print("UDP port: ");
  Serial.println(PC_PORT);

  Serial.println("UDP transmission ready");
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  // Wi-Fi 연결이 끊어진 경우
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");

    delay(1000);
    return;
  }

  packetCount++;

  // UDP 패킷 시작
  int beginResult =
    udp.beginPacket(PC_IP, PC_PORT);

  if (beginResult == 0) {
    Serial.println("UDP beginPacket failed");

    delay(1000);
    return;
  }

  // 데이터 작성
  udp.print("Hello UDP");

  // 패킷 전송
  int sendResult = udp.endPacket();

  if (sendResult == 1) {
    Serial.print("Send #");
    Serial.print(packetCount);
    Serial.println(": Hello UDP");
  } else {
    Serial.print("UDP send failed #");
    Serial.println(packetCount);
  }

  delay(1000);
}