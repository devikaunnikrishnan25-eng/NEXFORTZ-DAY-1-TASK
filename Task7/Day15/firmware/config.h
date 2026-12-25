#pragma once

#ifdef NEXFORZ_PLATFORM
  // Planned endpoints, not live yet
  #define NEXFORZ_HTTP_URL  "https://careers.nexforz.com/api/v1/iot/telemetry"
  #define NEXFORZ_MQTT_HOST "careers.nexforz.com"
  #define NEXFORZ_MQTT_PORT 8883
#else
  // Lab Mosquitto
  #define NEXFORZ_HTTP_URL  ""
  #define NEXFORZ_MQTT_HOST "test.mosquitto.org"
  #define NEXFORZ_MQTT_PORT 1883
#endif

#define DEVICE_TOKEN "REPLACE_ME"   // never commit a real token
