#include <WiFi.h>

// 실제 Wi-Fi 또는 핫스팟 정보로 변경
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Pre-Lab 0: Wi-Fi Check");
  Serial.println("========================");

  // ESP32를 Wi-Fi Station 모드로 설정
  WiFi.mode(WIFI_STA);

  // 기존 연결 정보 초기화
  WiFi.disconnect(true);
  delay(1000);

  // Wi-Fi 연결 시작
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting");

  // 최대 20초 동안 연결 시도
  unsigned long startTime = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startTime < 20000
  ) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  // 연결 실패
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi connection failed");

    Serial.print("Wi-Fi status code: ");
    Serial.println(WiFi.status());

    Serial.println(
      "Check SSID, password, and 2.4 GHz."
    );

    return;
  }

  // 연결 성공
  Serial.println("Connected!");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  Serial.print("Gateway: ");
  Serial.println(WiFi.gatewayIP());

  Serial.print("Subnet mask: ");
  Serial.println(WiFi.subnetMask());

  Serial.print("Signal strength RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  Serial.println();
  Serial.println(
    "Run ping [ESP32 IP] on the PC."
  );
}

void loop() {
  // Wi-Fi 연결 상태를 5초마다 확인
  static unsigned long previousTime = 0;

  if (millis() - previousTime >= 5000) {
    previousTime = millis();

    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Wi-Fi connected | IP: ");
      Serial.print(WiFi.localIP());

      Serial.print(" | RSSI: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
    } else {
      Serial.println("Wi-Fi disconnected");
    }
  }
}