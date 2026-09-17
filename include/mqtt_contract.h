#pragma once

// Frozen Mystique leaves.
// Status: hcm1989/asteroid-m@4186dd2
// power_w: asteroid-m@c205039 — FC3 50536 Active P (raw*10 → W)
// v0.7: asteroid-m@08b1675 — voltage_v / current_a / frequency_hz / energy_wh
// Prefix only: qe/asteroid-m/mystique/. Do not extend home/muscle/.

static const char kStatusTopic[] = "qe/asteroid-m/mystique/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;

static const char kPowerTopic[] = "qe/asteroid-m/mystique/power_w";
static const char kVoltageTopic[] = "qe/asteroid-m/mystique/voltage_v";
static const char kCurrentTopic[] = "qe/asteroid-m/mystique/current_a";
static const char kFrequencyTopic[] = "qe/asteroid-m/mystique/frequency_hz";
static const char kEnergyTopic[] = "qe/asteroid-m/mystique/energy_wh";

static const int kTelemetryQos = 1;
static const bool kTelemetryRetain = true;

static const char kMqttClientId[] = "mystique";
static const int kMqttKeepAliveSec = 30;
