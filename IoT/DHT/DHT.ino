#include <DHT.h>

#define DHT_TYPE DHT11
#define LED_PIN 16
#define DHT_PIN 32

DHT dht(DHT_PIN, DHT_TYPE);

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
}

void loop() {
  float tmp = dht.readTemperature();
  Serial.println(tmp);
  if(tmp >= 30.0){
    digitalWrite(LED_PIN, HIGH);
  }else{
    digitalWrite(LED_PIN, LOW);
  }
  delay(2000);
}
