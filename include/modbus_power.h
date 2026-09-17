#pragma once

#include <Arduino.h>

// Countis E03 Modbus RTU — status companion reads (FC3 only).
// After Wi-Fi/MQTT up: drive GPIO0 DE/RE. Flash still uses GPIO0 LOW at reset.

void modbusPowerBegin();
void modbusPowerPoll();
