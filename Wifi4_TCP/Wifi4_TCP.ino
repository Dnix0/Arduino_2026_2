#include <WiFi.h>

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

#define SERVER_IP "172.20.10.2"
#define SERVER_PORT 12345

WiFiClient client;

unsigned long previousSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

unsigned long previousReconnectTime = 0;
const unsigned long RECONNECT_INTERVAL = 3000;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("Experiment 2: TCP Client");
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

  Serial.print("Server IP: ");
  Serial.println(SERVER_IP);

  Serial.print("Server port: ");
  Serial.println(SERVER_PORT);

  Serial.print("Connecting to TCP server... ");

  if (client.connect(SERVER_IP, SERVER_PORT)) {
    Serial.println("Connected!");
  } else {
    Serial.println("Failed!");
  }
}

void loop() {
  unsigned long currentTime = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    delay(1000);
    return;
  }

  if (!client.connected()) {
    if (
      currentTime - previousReconnectTime >=
      RECONNECT_INTERVAL
    ) {
      previousReconnectTime = currentTime;

      client.stop();

      Serial.print("Reconnecting to TCP server... ");

      if (client.connect(SERVER_IP, SERVER_PORT)) {
        Serial.println("Connected!");
      } else {
        Serial.println("Failed!");
      }
    }

    delay(10);
    return;
  }

  if (
    currentTime - previousSendTime >=
    SEND_INTERVAL
  ) {
    previousSendTime = currentTime;

    client.println("Hello TCP");

    Serial.println("TCP sent: Hello TCP");
  }

  delay(10);
}