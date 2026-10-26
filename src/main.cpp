#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "modbus_power.h"
#include "mqtt_status.h"
#include "secrets.h"

static WiFiClient net;
static uint32_t lastWifiAttemptMs = 0;
static uint32_t lastMqttAttemptMs = 0;
static bool mqttAnnounced = false;
static const uint32_t kWifiBackstopMs = 30000;

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  // v1.38f (b): no modem sleep, so DTIM wake latency and the 3 s modem-sleep
  // TCP timer stay out of every ack round trip. Set before WiFi.begin().
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("wifi connecting");
}

void setup() {
  pinMode(0, INPUT_PULLUP);

  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("mystique v1.38f reconnect(timeout5s,nosleep)+auth+status+power(2s)+V/I/F/energy reboot-guard");
  Serial.println("cite asteroid-m@4186dd2 @c205039 @08b1675");
  // v1.38f (d): serial-only boot diagnostics (no MQTT change).
  Serial.print("reset reason: ");
  Serial.println(ESP.getResetReason());

  connectWifi();
  Serial.print("wifi sleep mode: ");
  Serial.println(static_cast<int>(WiFi.getSleepMode()));
  mqttStatusBegin(net);
  modbusPowerBegin();
}

void loop() {
  const uint32_t now = millis();

  if (!WiFi.isConnected()) {
    mqttAnnounced = false;
    // v1.38f (c): SDK auto-reconnect does the work; no WiFi.disconnect()
    // (it erased the station config and aborted associations). begin() only
    // as a 30 s backstop. Runs only while WiFi is down, so a healthy MQTT
    // session is never torn down here.
    if (now - lastWifiAttemptMs > kWifiBackstopMs) {
      lastWifiAttemptMs = now;
      Serial.println("wifi retry");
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
