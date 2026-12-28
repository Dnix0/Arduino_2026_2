#include <WiFi.h>
#include <WiFiUdp.h>

// ==================================================
// Wi-Fi 설정
// ==================================================

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// PC의 현재 Wi-Fi IPv4 주소
#define PC_IP "172.20.10.2"
#define PC_PORT 12345

WiFiUDP udp;

// 전송 번호
int packetCount = 1;

// 전송 완료 여부
bool transmissionFinished = false;

// 전송 주기
unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

// ==================================================
// 초기 설정
// ==================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 5: UDP Test");
  Serial.println("========================");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("PC IP: ");
  Serial.println(PC_IP);

  Serial.print("UDP port: ");
  Serial.println(PC_PORT);

  Serial.println("UDP 10-packet test ready");
}

// ==================================================
// 반복 실행
// ==================================================

void loop() {
  if (transmissionFinished) {
    delay(100);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    delay(1000);
    return;
  }

  if (
    millis() - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime = millis();

    // Test Packet n 문자열 생성
    char message[32];

    snprintf(
      message,
      sizeof(message),
      "Test Packet %d",
      packetCount
    );

    // UDP 패킷 전송
    udp.beginPacket(PC_IP, PC_PORT);
    udp.print(message);

    int result = udp.endPacket();

    Serial.print("UDP Send ");
    Serial.print(packetCount);
    Serial.print("/10: ");
    Serial.print(message);

    if (result == 1) {
      Serial.println(" | send request completed");
    } else {
      Serial.println(" | send failed");
    }

    packetCount++;

    // 10회 전송 후 종료
    if (packetCount > 10) {
      transmissionFinished = true;

      Serial.println();
      Serial.println("UDP transmission completed");
      Serial.println("Total send attempts: 10");
    }
  }

  delay(10);
}