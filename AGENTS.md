# AGENTS.md

Mystique ESP-01 + Countis E03. Not Sabretooth / Magneto / Apocalypse. Do not call it Home Muscle.

- E03 reviews. Helder flashes. No bot flash or OTA.
- Cite `asteroid-m@4186dd2` status; `@c205039` power_w (50536 raw*10); `@08b1675` V/I/F/energy.
- Prefix `qe/asteroid-m/mystique/` only. Never invent Modbus addresses.
- Never write to the Countis meter without explicit Helder OK.
- Client id `mystique`. Board `esp01_1m`.

## Hardware lock (Helder 2026-09-16)

- TX GPIO1 → DI; RX GPIO3 → RO; GPIO0 → DE+RE (HIGH boot; LOW flash; after MQTT TX=HIGH RX=LOW); GPIO2 LED
- 5 V in; 3.3 V DD4012SA to ESP Vcc/EN only; 5 V to MAX485; GNDs common

## Serial / Modbus

- Addr=1, 19200, 8N1. FC3 only. Poll: power_w (50536) ~2 s; V/I/F/energy ~10 s (v0.89, lib/poll_sched).
- 50536 P → power_w (raw*10 W, proven)
- 50520 V1 → voltage_v (/100)
- 50528 I1 → current_a (/1000)
- 50526 F → frequency_hz (/100)
- 25987 Ea+ ×1000 + 25989 rEa+/10 → energy_wh (Wh, one FC3 ×3); fallback 50770 Ea+ ×1000; never decrease (v0.84 floor seeded from retained energy_wh)
- No FC6/16. No HA this slice.

## Ready-when

Each MQTT leaf vs Countis LCD at the same moment; scale nits OK.

## Enforcement

Register, scale, and telemetry topic live in `include/leaf_contract.h`. `python3 scripts/check_leaf_contract.py` fails when this file, `README.md`, or `src/modbus_power.cpp` disagrees with that header. `pio test -e native` runs the LCD witnesses. Do not flash from that command.
