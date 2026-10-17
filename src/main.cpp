#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "modbus_power.h"
#include "mqtt_status.h"
#include "secrets.h"

static WiFiClient net;
static uint32_t lastWifiAttemptMs = 0;
static uint32_t lastMqttAttemptMs = 0;
static bool mqttAnnounced = false;

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("wifi connecting");
}

void setup() {
  pinMode(0, INPUT_PULLUP);

  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("mystique v1.23 auth+status+power(2s)+V/I/F/energy reboot-guard");
  Serial.println("cite asteroid-m@4186dd2 @c205039 @08b1675");

  connectWifi();
  mqttStatusBegin(net);
  modbusPowerBegin();
}

void loop() {
  const uint32_t now = millis();

  if (!WiFi.isConnected()) {
    mqttAnnounced = false;
    if (now - lastWifiAttemptMs > 5000) {
      lastWifiAttemptMs = now;
      Serial.println("wifi retry");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    delay(50);
    return;
  }

  if (lastMqttAttemptMs == 0 || now - lastMqttAttemptMs > 3000) {
    lastMqttAttemptMs = now == 0 ? 1 : now;
    if (mqttStatusEnsureConnected()) {
      if (!mqttAnnounced) {
        mqttAnnounced = true;
        Serial.println("mqtt connected");
      }
    } else {
      mqttAnnounced = false;
      Serial.println("mqtt retry");
    }
  }

  mqttStatusLoop();
  modbusPowerPoll();
  delay(10);
}
