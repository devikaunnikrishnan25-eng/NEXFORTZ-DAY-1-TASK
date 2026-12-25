#include "CloudTransport.h"

void CloudTransport::begin() {
#ifdef NEXFORZ_PLATFORM
  Serial.println("Mode: NEXFORZ (planned)");
#else
  Serial.println("Mode: LAB Mosquitto");
#endif
  Serial.printf("MQTT: %s:%d\n", NEXFORZ_MQTT_HOST, NEXFORZ_MQTT_PORT);
}

bool CloudTransport::publish(const SensorBundle& d) {
  char json[200];
  snprintf(json, sizeof(json),
    "{\"schema_version\":1,\"device_id\":\"%s\",\"ts_ms\":%lu,\"temperature\":%.1f,\"humidity\":%.1f}",
    d.deviceId, d.timestampMs, d.temperature, d.humidity);
  Serial.print("[STUB] would publish: ");
  Serial.println(json);
  return true;
}
