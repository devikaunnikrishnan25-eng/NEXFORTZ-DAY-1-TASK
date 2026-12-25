#include <DHT.h>
#include "CloudTransport.h"

#define DHT_PIN  4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);
CloudTransport cloud;

void setup() {
  Serial.begin(115200);
  dht.begin();
  cloud.begin();
}

void loop() {
  delay(5000);

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("DHT read failed, check wiring");
    return;
  }

  SensorBundle data = {"esp32-devi-01", millis(), t, h};
  cloud.publish(data);
}
