#include "mqtt_status.h"

#include "mqtt_contract.h"
#include "secrets.h"

static MQTTClient mqtt(256);
static WiFiClient* net_ = nullptr;

static void publishBirth() {
  mqtt.publish(kStatusTopic, kPayloadOnline, kStatusRetain, kStatusQos);
}

static bool connectMqtt() {
  mqtt.setKeepAlive(kMqttKeepAliveSec);
  mqtt.setWill(kStatusTopic, kPayloadOffline, kStatusRetain, kStatusQos);

  bool ok;
  if (MQTT_USER[0] == '\0') {
    ok = mqtt.connect(kMqttClientId);
  } else {
    ok = mqtt.connect(kMqttClientId, MQTT_USER, MQTT_PASSWORD);
  }
  if (!ok) {
    return false;
  }
  publishBirth();
  return true;
}

void mqttStatusBegin(WiFiClient& net) {
  net_ = &net;
  mqtt.begin(MQTT_HOST, MQTT_PORT, net);
}

bool mqttStatusEnsureConnected() {
  if (mqtt.connected()) {
    return true;
  }
  if (!WiFi.isConnected() || net_ == nullptr) {
    return false;
  }
  return connectMqtt();
}

void mqttStatusLoop() {
  mqtt.loop();
}

bool mqttConnected() {
  return mqtt.connected();
}

bool mqttPublish(const char* topic, const char* payload, bool retain, int qos) {
  if (!mqtt.connected()) {
    return false;
  }
  return mqtt.publish(topic, payload, retain, qos);
}
