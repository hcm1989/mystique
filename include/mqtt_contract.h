#pragma once

// Frozen Mystique leaves.
// Status: hcm1989/asteroid-m@4186dd2
// power_w: asteroid-m@c205039 — Countis FC3 50536 Sum Active Power P
// Prefix only: qe/asteroid-m/mystique/. Do not extend home/muscle/.

static const char kStatusTopic[] = "qe/asteroid-m/mystique/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;

static const char kPowerTopic[] = "qe/asteroid-m/mystique/power_w";
static const int kPowerQos = 1;
static const bool kPowerRetain = true;

static const char kMqttClientId[] = "mystique";
static const int kMqttKeepAliveSec = 30;
