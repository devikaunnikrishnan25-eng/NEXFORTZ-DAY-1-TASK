# IoT Lab Notes: Day 13, MQTT Subscribe & Remote Commands

## Objective

Let the node receive commands, act on them safely and report the result.

## Setup

| Item | Detail |
|---|---|
| Broker | Mosquitto on the laptop, port 1883 |
| Network | ESP32 and laptop on the same hotspot |
| Node ID | `node-01` |
| Actuator | LED on GPIO 26 (no relay or high voltage used) |

## Command flow

1. The ESP32 connects and subscribes to the command topic at QoS 1.
2. The callback only copies the message into a buffer.
3. `loop()` parses the JSON and checks `command_id` and `cmd`.
4. A repeated `command_id` is ignored.
5. A new command is carried out, or rejected, and an ACK is published.

## Safety checks

| Check | Response |
|---|---|
| Invalid JSON | Error ACK `invalid JSON` |
| Missing or long `command_id` (over 36 characters) | Error ACK `bad command_id` |
| Interval outside 10 to 3600 s | Error ACK |
| Unknown `cmd` | Error ACK `unknown cmd` |
| Repeated `command_id` | Ignored, no ACK |

The first three checks are in the code but were not tested in this session.

## What I learned

- A callback should be short, with the real work done in `loop()`.
- QoS 1 can deliver a message more than once, so commands need an ID.
- An ID list kept in RAM does not survive a restart.
- Subscribing only to the node's own topic avoids unwanted messages on a small device.

## Possible improvements

- Save processed IDs to flash.
- Use TLS, login credentials and topic permissions outside the lab.
