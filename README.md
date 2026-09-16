# Mystique

QE CyberHome ESP-01 + Countis E03. Do not call it Home Muscle.

- Owner: E03 specifies/designs/reviews. Helder flashes ESP-01. No bot flash or OTA.
- Cite: `asteroid-m@4186dd2` — Mystique status + LWT freeze.
- Prefix only: `qe/asteroid-m/mystique/`. Do not extend `home/muscle/`.
- Broker: existing Magneto Mosquitto `192.168.68.109:1883` (reuse `sabretooth` user until Helder sets a dedicated `mystique` passwd).

## Frozen leaf (v0.5 hello)

| Topic | Payloads | Retain | QoS | Birth | LWT |
| --- | --- | --- | --- | --- | --- |
| `qe/asteroid-m/mystique/status` | `online` \| `offline` | yes | 1 | `online` | `offline` |

## Build / flash (Helder only)

ESP-01: hold **GPIO0** low at reset to enter flash mode; release after upload.

```bash
cp include/secrets.example.h include/secrets.h
# edit secrets.h
pio run -e esp01_1m -t upload
```

Ready-when: birth `online` on connect; clean unplug / disconnect publishes LWT `offline` (retained).

## Out of scope this slice

Energy registers, Modbus map, HA package, Sabretooth coils, Apocalypse, system-version promote, kubectl.
