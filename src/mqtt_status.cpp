#include "mqtt_status.h"

#include "mqtt_contract.h"
#include "secrets.h"

// v1.23: dedicated broker user (paper v1.23 §7: user "mystique"). No
// anonymous fallback; credentials only from gitignored include/secrets.h.
#if !defined(MQTT_USER) || !defined(MQTT_PASSWORD)
#error "include/secrets.h must define MQTT_USER and MQTT_PASSWORD (v1.23: dedicated mystique user; see include/secrets.example.h)"
#endif

#include <energy_seed.h>

static MQTTClient mqtt(256);
static WiFiClient* net_ = nullptr;

// v1.38f (a): command timeout for CONNACK/PUBACK/SUBACK/UNSUBACK/PINGRESP waits.
// The arduino-mqtt 2.5.2 default is 1000 ms; 5000 ms leaves room for one lwIP
// retransmit (initial RTO ~3 s). Local constant, not part of the contract.
static const int kMqttCommandTimeoutMs = 5000;

// v1.38f (d): serial-only session tracking for the drop log line.
static bool sessionUp = false;
static uint32_t sessionStartMs = 0;

static void logMqttErr() {
  Serial.print(" err=");
  Serial.print(static_cast<int>(mqtt.lastError()));
  Serial.print(" rc=");
  Serial.print(static_cast<int>(mqtt.returnCode()));
}

// One line per session end: lastError, returnCode, session length, RSSI.
static void logDropIfEnded() {
  if (!sessionUp || mqtt.connected()) {
    return;
  }
  sessionUp = false;
  Serial.print("mqtt drop");
  logMqttErr();
  Serial.print(" up_s=");
  Serial.print(static_cast<unsigned long>((millis() - sessionStartMs) / 1000));
  Serial.print(" rssi=");
  Serial.println(WiFi.RSSI());
}

// v0.84 reboot guard: once-per-boot subscribe to our own retained energy_wh.
static energy_seed::SeedWindow seedWin;

// Advanced callback: real byte length, so an embedded NUL is seen (and
// rejected by the parser) instead of truncating the payload.
static void onMqttMessage(MQTTClient* client, char topic[], char bytes[], int length) {
  (void)client;
  if (strcmp(topic, kEnergyTopic) != 0 || length < 0) {
    return;
  }
  // Never publish in response; only record the seed decision.
  seedWin.onMessage(bytes, static_cast<size_t>(length));
}

static void publishBirth() {
  mqtt.publish(kStatusTopic, kPayloadOnline, kStatusRetain, kStatusQos);
}

static bool connectMqtt() {
  mqtt.setKeepAlive(kMqttKeepAliveSec);
  mqtt.setWill(kStatusTopic, kPayloadOffline, kStatusRetain, kStatusQos);

  static_assert(sizeof(MQTT_USER) > 1, "MQTT_USER must not be empty (v1.23: no anonymous)");
  static_assert(sizeof(MQTT_PASSWORD) > 1, "MQTT_PASSWORD must not be empty (v1.23)");
  // Log the username only (once per boot); never the password.
  static bool userLogged = false;
  if (!userLogged) {
    userLogged = true;
    Serial.print("mqtt user: ");
    Serial.println(MQTT_USER);
  }
  const bool ok = mqtt.connect(kMqttClientId, MQTT_USER, MQTT_PASSWORD);
  if (!ok) {
    Serial.print("mqtt connect failed");
    logMqttErr();
    Serial.println();
    return false;
  }
  sessionUp = true;
  sessionStartMs = millis();
  publishBirth();
  const bool wasDecided = seedWin.decided();
  if (!seedWin.onConnect(millis())) {
    if (!wasDecided) {
      Serial.println("energy seed: gave up after undecided windows, none");
    }
  } else {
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
  mqtt.setTimeout(kMqttCommandTimeoutMs);
  mqtt.onMessageAdvanced(onMqttMessage);
}

bool mqttStatusEnsureConnected() {
  if (mqtt.connected()) {
    return true;
  }
  logDropIfEnded();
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
