#pragma once

// Frozen Mystique v0.5 status leaf. Cite hcm1989/asteroid-m@4186dd2.
// Prefix only: qe/asteroid-m/mystique/. Do not extend home/muscle/.
// Status + LWT only this slice. No energy/Modbus topics.

static const char kStatusTopic[] = "qe/asteroid-m/mystique/status";
static const char kPayloadOnline[] = "online";
static const char kPayloadOffline[] = "offline";
static const int kStatusQos = 1;
static const bool kStatusRetain = true;
static const char kMqttClientId[] = "mystique";
static const int kMqttKeepAliveSec = 30;
