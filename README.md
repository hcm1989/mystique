# Mystique

QE CyberHome ESP-01 + Countis E03. Do not call it Home Muscle.

- Owner: E03 specifies/designs/reviews. Helder flashes ESP-01. No bot flash or OTA.
- Cite: `asteroid-m@4186dd2` (status), `@c205039` (power_w / Countis **50536** Active P).
- Prefix only: `qe/asteroid-m/mystique/`. Do not extend `home/muscle/`.
- Broker: Magneto Mosquitto `192.168.68.109:1883` (user `sabretooth` until dedicated `mystique`).

## Frozen leaves

| Topic | Payloads | Retain | QoS | Notes |
| --- | --- | --- | --- | --- |
| `qe/asteroid-m/mystique/status` | `online` \| `offline` | yes | 1 | birth / LWT |
| `qe/asteroid-m/mystique/power_w` | number (W) | yes | 1 | FC3 50536 Active P; ~10s |

## Serial (Helder)

Addr=1, 19200, 8N1. GPIO0 DE/RE after Wi-Fi/MQTT up.

## Build / flash (Helder only)

ESP-01: hold **GPIO0** low at reset to flash; for run, GPIO0 pulled HIGH through reset.

```bash
cp include/secrets.example.h include/secrets.h
# edit secrets.h
pio run -e esp01_1m -t upload
```

Ready-when: status birth `online`; `power_w` updates ~10s with plausible watts; unplug → LWT `offline`.

## Hardware lock

| Signal | ESP-01 | MAX485 / note |
| --- | --- | --- |
| TX | GPIO1 | DI |
| RX | GPIO3 | RO |
| DE/RE | GPIO0 | tied; HIGH boot; LOW flash; RTU TX=HIGH RX=LOW |
| LED | GPIO2 | LED only |

## Out of scope this slice

Extra Countis registers, HA package, energy dashboard, Apocalypse, system-version promote, kubectl.
