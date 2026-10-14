#pragma once

#include <MQTT.h>
#include <ESP8266WiFi.h>

void mqttStatusBegin(WiFiClient& net);
bool mqttStatusEnsureConnected();
void mqttStatusLoop();
bool mqttConnected();
bool mqttPublish(const char* topic, const char* payload, bool retain, int qos);

// v0.84: true once the energy seed window closed (message or 5 s timeout).
bool mqttEnergySeedDecided(bool* hasSeed, uint64_t* seedWh);
