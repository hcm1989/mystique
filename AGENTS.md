# AGENTS.md

Mystique ESP-01 + Countis E03. Not Sabretooth / Magneto / Apocalypse. Do not call it Home Muscle.

- E03 reviews. Helder flashes. No bot flash or OTA.
- Cite `asteroid-m@4186dd2` status + LWT.
- Prefix `qe/asteroid-m/mystique/` only. No energy/Modbus topics until Helder opens that slice.
- Never write to the Countis meter without explicit Helder OK.
- v0.5: status + LWT only. ESP8266 `esp01_1m`. Client id `mystique`.

## Hardware lock (Helder 2026-09-16)

Board: ESP-01 + MAX485 + Countis E03.

Power:
- 5 V input.
- 3.3 V from DD4012SA to ESP-01 Vcc/EN only.
- 5 V rail to RS485 module + regulator input.
- GNDs common.

Pins:
- TX GPIO1 → MAX485 DI
- RX GPIO3 → MAX485 RO
- GPIO0 → MAX485 DE and RE tied (idle HIGH for boot; LOW at reset = flash mode)
- GPIO2 → LED only

Countis A/B on converter A/B. Meter GND per E03 manual.

## v0.5 hello scope

- Leaf: `qe/asteroid-m/mystique/status` online|offline QoS 1 retain birth online LWT offline (`4186dd2`)
- Broker: Magneto `192.168.68.109:1883` user `sabretooth` until dedicated `mystique` user
- **NO** Modbus, no energy registers, no RS485 traffic, no HA this slice
- Same UART as USB flash — do not use the bus in v0.5
