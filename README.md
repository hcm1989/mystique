# Mystique

QE CyberHome ESP-01 + Countis E03. Do not call it Home Muscle.

- Owner: E03 specifies/designs/reviews. Helder flashes ESP-01. No bot flash or OTA.
- Cite: `asteroid-m@4186dd2` — Mystique status + LWT freeze.
- Prefix only: `qe/asteroid-m/mystique/`. Do not extend `home/muscle/`.
- Broker: Magneto Mosquitto `192.168.68.109:1883` (reuse `sabretooth` user until dedicated `mystique` passwd).

## Frozen leaf (v0.5 hello)

| Topic | Payloads | Retain | QoS | Birth | LWT |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/mystique/status` | `online` \| `offline` | yes | 1 | `online` | `offline` |

## Build / flash (Helder only)

```bash
cp include/secrets.example.h include/secrets.h   # fill WiFi + MQTT password
pio run -e esp01_1m -t upload
```

Ready-when: birth `online` on connect; clean power-loss / disconnect publishes LWT `offline` (retained).

## Out of scope this slice

Energy registers, Modbus map, HA package, Sabretooth coils, Apocalypse, system-version promote, kubectl, OTA.

## v0.5 hello (this branch)

- PlatformIO env `esp01_1m` (ESP8266 / ESP-01 1M).
- Status + LWT only. Copy `include/secrets.example.h` → `include/secrets.h`.
- Ready-when: birth `online` retained; clean unplug / disconnect publishes LWT `offline`.

### Flash (Helder only)

```bash
cp include/secrets.example.h include/secrets.h   # fill WiFi + MQTT
pio run -e esp01_1m -t upload
```

Bots do not flash.
