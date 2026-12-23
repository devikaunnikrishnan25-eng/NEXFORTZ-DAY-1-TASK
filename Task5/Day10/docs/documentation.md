# Day 10 Report: MQTT Publish/Subscribe

**Nexforz IoT Learning Lab, Phase 2 (Cloud and MQTT), Task 5**
**Date:** 23 December 2026

## 1. Objective

Understand the MQTT publish/subscribe model and publish sensor JSON from an ESP32 to a local Mosquitto broker on `nexforz/bench/node01/telemetry`.

## 2. Hardware and software

| Item | Detail |
|---|---|
| Board | ESP32 Dev Module |
| Sensor | DHT22, DATA on GPIO 4 |
| Broker | Mosquitto 2.1.4 on Windows |
| Broker address | 192.168.1.9:1883 |
| IDE | Arduino IDE 2.3.9 |
| Libraries | PubSubClient, DHT, ArduinoJson |

## 3. Concepts

| Term | Meaning |
|---|---|
| Broker | Receives messages and delivers them to subscribers |
| Client | A device or program connected to the broker; it can publish, subscribe or both |
| Topic | The named address of a message, case-sensitive |
| Payload | The message content |
| Retained message | The last value the broker keeps and gives to new subscribers |
| Last Will (LWT) | A message the broker publishes if a client disconnects unexpectedly |

The publisher does not need the subscriber's address. Both only need to reach the broker.

## 4. Procedure

1. Installed Mosquitto and checked the version.
2. Stopped the background Mosquitto service.
3. Created `local.conf` with `listener 1883` and `allow_anonymous true`.
4. Started the broker with that file.
5. Subscribed with `mosquitto_sub` to `nexforz/bench/+/telemetry`.
6. Published a test message with `mosquitto_pub`.
7. Installed PubSubClient and found the laptop's IPv4 address with `ipconfig`.
8. Wired the DHT22 and uploaded the publisher sketch.
9. Checked the readings in the Serial Monitor and `mosquitto_sub`.
10. Tested the Last Will by unplugging the ESP32.

## 5. Firmware behaviour

- Connects to Wi-Fi, then to the broker.
- Publishes a reading every 5 seconds with QoS 0.
- Retries Wi-Fi every 10 seconds and MQTT every 5 seconds if disconnected.
- Skips publishing if the sensor read fails.
- Publishes a retained `online` status, with a retained `offline` Last Will.

## 6. Results

| Test | Result |
|---|---|
| Manual pub/sub with typed data | Message received |
| ESP32 connection to broker | Connected |
| Sensor telemetry | Received every 5 s |
| Temperature seen | About 29 to 30 °C |
| Humidity seen | About 65% to 90% |
| Last Will | `online`, then `offline` after unplugging |

The reconnect logic is in the sketch but was not tested separately. QoS 1 commands were studied but not tested.

## 7. Problem and fix

| Problem | How it was checked | Cause |
|---|---|---|
| `DHT22 read failed` | Ran a sensor-only sketch without Wi-Fi or MQTT, which also failed | Faulty jumper wire |

## 8. QoS for telemetry and commands

| Point | QoS 0 | QoS 1 |
|---|---|---|
| Delivery | At most once | At least once |
| Acknowledgement | None | PUBACK |
| Duplicates | No | Possible |
| Suits | Frequent readings | Commands such as fan ON |

## 9. MQTT and HTTP

| Point | MQTT | HTTP |
|---|---|---|
| Model | Publish/subscribe | Request/response |
| Connection here | Stays open to the broker | Device sends requests to the server |
| Suits | Frequent telemetry and commands | Uploading to or reading from a web API, as on Day 7 |

## 10. Security note

The broker accepted anonymous connections without encryption. This is acceptable only for a trusted local test network.

## 11. Conclusion

Sensor readings travelled from the ESP32 through the local broker to a subscriber, and the Last Will reported the node as offline after power was removed.
