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


## Hardware lock (Helder 2026-09-16)

ESP-01 + MAX485 + Countis E03. 5 V in; 3.3 V (DD4012SA) to ESP-01 Vcc/EN only; 5 V to RS485 + regulator; GNDs common.

| Signal | ESP-01 | MAX485 / note |
| --- | --- | --- |
| TX | GPIO1 | DI |
| RX | GPIO3 | RO |
| DE/RE | GPIO0 | tied; idle HIGH for boot; LOW at reset = flash |
| LED | GPIO2 | LED only |

Countis A/B on converter A/B. See `AGENTS.md`. **v0.5 does not drive RS485** (UART shared with USB flash).

## Out of scope this slice

Energy registers, Modbus map, HA package, Sabretooth coils, Apocalypse, system-version promote, kubectl.
