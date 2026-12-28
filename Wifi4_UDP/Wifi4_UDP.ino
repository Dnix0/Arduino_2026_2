#include <WiFi.h>
#include <WiFiUdp.h>

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// 현재 Wi-Fi에 연결된 PC의 IPv4 주소
#define PC_IP "172.20.10.2"
#define PC_PORT 12345

WiFiUDP udp;

unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

void setup() {
  Serial.begin(115200);
  delay(1000);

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
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (
    millis() - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime = millis();

    udp.beginPacket(PC_IP, PC_PORT);
    udp.print("Hello UDP");
    udp.endPacket();

    Serial.println("UDP sent: Hello UDP");
  }
}