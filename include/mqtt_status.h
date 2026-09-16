#pragma once

#include <MQTT.h>
#include <ESP8266WiFi.h>

void mqttStatusBegin(WiFiClient& net);
bool mqttStatusEnsureConnected();
void mqttStatusLoop();
