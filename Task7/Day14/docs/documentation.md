# HTTP REST vs MQTT vs CoAP: Polyhouse Protocol Selection

## 1. Comparison

| Point | HTTP REST | MQTT | CoAP |
|---|---|---|---|
| Model | Request/response | Publish/subscribe through a broker | Request/response, plus Observe |
| Transport | TCP | TCP | UDP |
| Usual ports (plain / secure) | 80 / 443 | 1883 / 8883 | 5683 / 5684 (DTLS) |
| Session | Per request, can be kept alive | Persistent, with keep-alive pings | No connection needed |
| Latency | High with a new TLS connection each time | Low once connected | Low, no TCP handshake |
| Delivery control | Status code (e.g. 202) | QoS 0, 1, 2 | Confirmable / non-confirmable |
| Receiving commands | Device must poll | Pushed to subscriber | Device acts as server, or uses Observe |
| Battery impact | Highest | Medium (connection stays open) | Lowest, suits sleepy nodes |
| Firewall / NAT | 443 usually allowed | 1883/8883 may be blocked | UDP often blocked, NAT mappings expire quickly |
| Developer ease | Very easy | Easy, needs a broker | Fewer tools and libraries |

## 2. Bytes for one telemetry event

Measured payload: **89 bytes** (ESP32 Serial Monitor, 25-12-2026).

`{"node_id":"polyhouse-node-01","timestamp":"unsynced","temperature":31.5,"humidity":74.6}`

The timestamp read `unsynced` in this message. A synced timestamp will change the size.

The totals below are calculated from this payload, not captured on the network. Topic: `nexforz/polyhouse/polyhouse-node-01/telemetry`, connection already open.

| Protocol | Message sent | With IP and transport headers, plus reply | Per day at 1 per 60 s |
|---|---|---|---|
| MQTT (QoS 0) | about 139 B | about 180 B | about 0.26 MB |
| CoAP (confirmable) | about 147 B | about 210 B | about 0.30 MB |
| HTTP POST (keep-alive) | about 340 B | about 600 B | about 0.86 MB |

TCP acknowledgements, keep-alives and TLS record overhead are not counted. A new HTTPS connection for every sample adds a few kilobytes of TLS handshake each time.

## 3. Decision matrix

| Use case | Choice | Reason |
|---|---|---|
| DHT22 reading every 60 s | MQTT | Small messages, live dashboard |
| Irrigate / stop commands | MQTT (QoS 1) | Pushed at once, can be acknowledged |
| Bulk log upload | HTTPS POST | One large transfer, passes most firewalls |
| Configuration upload | HTTPS | Simple request with a clear result |
| Soil moisture node on CR2032 (future) | CoAP | Short wake time over UDP |

## 4. Node tiers

1. **Mains-powered controller:** MQTT for telemetry and commands.
2. **Gateway:** MQTT on the local side, HTTPS to the cloud.
3. **Coin-cell sensor:** CoAP over a low-power radio such as Thread. Wi-Fi is a poor fit for a CR2032.

## 5. When HTTPS ingest complements the MQTT broker

- Use `careers.nexforz.com` HTTPS ingest for archival batches and as a backup path when MQTT ports are blocked.
- Do not send the same sample over both paths unless one is acting as the backup. If a sample is resent, give it a sequence number so duplicates can be removed.

## 6. Farm firewall notes

| Port | Use | Lab | Production |
|---|---|---|---|
| TCP 1883 | MQTT, unencrypted | Open on the laptop, local network only | Closed |
| TCP 8883 | MQTT over TLS | Not needed for the local test | Open outbound to the broker |
| TCP 443 | HTTPS ingest | Open outbound | Open outbound |
| TCP 80 | HTTP, unencrypted | Not needed | Closed |
| UDP 5683 | CoAP, unencrypted | Only while testing CoAP | Closed |
| UDP 5684 | CoAP over DTLS | Not needed yet | Local network or gateway only |

Devices should start connections outward, so that no inbound port forwarding is needed on the farm router.

## 7. Recommendation per node tier

| Node | Telemetry | Commands | Power approach |
|---|---|---|---|
| Mains ESP32 | MQTT every 60 s | MQTT, QoS 1 | Stay connected |
| Battery sensor | CoAP, longer interval | Checked on wake-up | Deep sleep between readings |

## 8. Link to the Nexforz platform (Day 15)

| Matrix choice | Platform need to confirm on Day 15 |
|---|---|
| MQTT for live telemetry | How the broker data reaches the dashboard |
| HTTPS for batches and backup | Ingest endpoint, API key and size limit |
| CoAP for battery nodes | Whether a CoAP gateway is needed |
