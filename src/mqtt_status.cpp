#include "mqtt_status.h"

#include "mqtt_contract.h"
#include "secrets.h"

#include <energy_seed.h>

static MQTTClient mqtt(256);
static WiFiClient* net_ = nullptr;

// v0.84 reboot guard: once-per-boot subscribe to our own retained energy_wh.
static energy_seed::SeedWindow seedWin;

static void onMqttMessage(String& topic, String& payload) {
  if (topic != kEnergyTopic) {
    return;
  }
  // Never publish in response; only record the seed decision.
  seedWin.onMessage(payload.c_str(), payload.length());
}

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
  if (seedWin.onConnect(millis())) {
    if (mqtt.subscribe(kEnergyTopic, kTelemetryQos)) {
      Serial.println("energy seed: subscribed");
    } else {
      Serial.println("energy seed: subscribe failed");
    }
  }
  return true;
}

void mqttStatusBegin(WiFiClient& net) {
  net_ = &net;
  mqtt.begin(MQTT_HOST, MQTT_PORT, net);
  mqtt.onMessage(onMqttMessage);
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
  const bool wasDecided = seedWin.decided();
  seedWin.tick(millis(), mqtt.connected());
  // Unsubscribe BEFORE any energy publish (modbusPowerPoll runs after this).
  if (seedWin.takeUnsubscribe()) {
    mqtt.unsubscribe(kEnergyTopic);
  }
  if (seedWin.decided() && !wasDecided) {
    Serial.print("energy seed: ");
    if (seedWin.hasSeed()) {
      Serial.println(static_cast<unsigned long long>(seedWin.seedWh()));
    } else {
      Serial.println("none");
    }
  }
}

bool mqttEnergySeedDecided(bool* hasSeed, uint64_t* seedWh) {
  if (!seedWin.decided()) {
    return false;
  }
  *hasSeed = seedWin.hasSeed();
  *seedWh = seedWin.seedWh();
  return true;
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
