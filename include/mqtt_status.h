#pragma once

#include <ESP8266WiFi.h>
#include <MQTT.h>

void mqttStatusBegin(WiFiClient& net);
bool mqttStatusEnsureConnected();
void mqttStatusLoop();
bool mqttPublish(const char* topic, const char* payload, bool retain, int qos);
