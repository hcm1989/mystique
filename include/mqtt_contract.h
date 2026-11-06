#pragma once

#include "leaf_contract.h"

static const char kStatusTopic[] = "qe/asteroid-m/mystique/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;

static const char* const kPowerTopic = leaf_contract::kPower.topic;
static const char* const kVoltageTopic = leaf_contract::kVoltage.topic;
static const char* const kCurrentTopic = leaf_contract::kCurrent.topic;
static const char* const kFrequencyTopic = leaf_contract::kFrequency.topic;
static const char* const kEnergyTopic = leaf_contract::kEnergyTopic;

static const int kTelemetryQos = 1;
static const bool kTelemetryRetain = true;

static const char kMqttClientId[] = "mystique";
static const int kMqttKeepAliveSec = 30;
