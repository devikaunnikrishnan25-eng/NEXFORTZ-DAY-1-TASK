#pragma once
#include <Arduino.h>
#include "config.h"

struct SensorBundle {
  const char* deviceId;
  unsigned long timestampMs;
  float temperature;
  float humidity;
};

class CloudTransport {
 public:
  void begin();
  bool publish(const SensorBundle& data);
};
