# AGENTS.md

Mystique ESP-01 + Countis E03. Not Sabretooth / Magneto / Apocalypse. Do not call it Home Muscle.

- E03 reviews. Helder flashes. No bot flash or OTA.
- Cite `asteroid-m@4186dd2` status + LWT; `@c205039` power_w (Countis FC3 **50536** Active P).
- Prefix `qe/asteroid-m/mystique/` only. Never invent Modbus addresses.
- Never write to the Countis meter without explicit Helder OK.
- Client id `mystique`. ESP8266 `esp01_1m`.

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
- GPIO0 → MAX485 DE and RE tied (HIGH through reset for normal boot; LOW at reset = flash mode; after MQTT up, drive for RTU: HIGH=TX LOW=RX)
- GPIO2 → LED only

Countis A/B on converter A/B. Meter GND per E03 manual.

## Serial / Modbus (Helder screen)

- Addr=1, bAu=19200, Prty=n (8N1)
- v0.6 reads **only** FC3 **50536** Sum Active Power P (S32, LSB=10 W (LCD calibrate)) → `power_w`
- Parked (not this slice): frequency=50526, current=50528, ACTIVE_ENERGY=19843, and 50538 (= Reactive Q)

## v0.6 scope

- Keep `qe/asteroid-m/mystique/status` online|offline (`4186dd2`)
- Publish `qe/asteroid-m/mystique/power_w` number W ~10s (`c205039`)
- No HA, no energy dashboard, no extra registers, no Countis writes
