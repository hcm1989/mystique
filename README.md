# Mystique

QE CyberHome ESP-01 + Countis E03. Do not call it Home Muscle.

Cite: `asteroid-m@4186dd2` (status), `@c205039` (power_w), `@08b1675` (voltage_v / current_a / frequency_hz / energy_wh).

## Frozen leaves

| Topic | Source | Notes |
| --- | --- | --- |
| `.../status` | birth/LWT | online\|offline |
<!-- leaf-contract:start -->
| `.../power_w` | FC3 50536 | raw*10 → W |
| `.../voltage_v` | FC3 50520 | /100 → V |
| `.../current_a` | FC3 50528 | /1000 → A |
| `.../frequency_hz` | FC3 50526 | /100 → Hz |
| `.../energy_wh` | FC3 25987 x3, fallback 50770 | Ea+ *1000 + rEa+/10 Wh |
<!-- leaf-contract:end -->

Broker: Magneto `192.168.68.109:1883` own user `mystique` (v1.23; `MQTT_USER`/`MQTT_PASSWORD` in gitignored `include/secrets.h`, required). Helder flashes `esp01_1m` (GPIO0 HIGH run / LOW flash).

v1.38f reconnect: MQTT command timeout 5 s (`setTimeout(5000)`, library default 1 s), WiFi modem sleep off (`WIFI_NONE_SLEEP`), WiFi backstop `begin()` every 30 s without `disconnect()`; serial-only drop/reset logs.

Ready-when: all leaves vs Countis LCD; scale nits allowed.
