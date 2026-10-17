#pragma once

// Copy this file to include/secrets.h (gitignored). Helder fills at flash time.
// Existing Magneto Mosquitto. No new broker. v1.23: dedicated MQTT user
// "mystique" (Helder creates it on the broker with mosquitto_passwd or the
// add-on logins). MQTT_USER and MQTT_PASSWORD are required and non-empty;
// anonymous is no longer supported. Never commit the real password.

#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define MQTT_HOST "192.168.68.109"
#define MQTT_PORT 1883
#define MQTT_USER "mystique"
#define MQTT_PASSWORD "YOUR_MQTT_PASSWORD"
