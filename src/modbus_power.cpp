#include "modbus_power.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"

static const uint8_t kSlaveAddr = 1;
static const uint32_t kBaud = 19200;
static const uint8_t kDeRePin = 0;
static const uint32_t kPollMs = 10000;
static const uint32_t kRxTimeoutMs = 800;
static const uint16_t kInterReqMs = 80;

static bool busArmed = false;
static uint32_t lastPollMs = 0;

static uint16_t crc16Modbus(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 1) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

static void setTx(bool tx) {
  digitalWrite(kDeRePin, tx ? HIGH : LOW);
  delayMicroseconds(100);
}

static void armBus() {
  if (busArmed) {
    return;
  }
  pinMode(kDeRePin, OUTPUT);
  setTx(false);
  Serial.flush();
  Serial.end();
  Serial.begin(kBaud, SERIAL_8N1);
  delay(20);
  busArmed = true;
}

// Returns true on U32 ok. On fail, logs reg + reason (timeout/exc/hdr/crc).
static bool fc3ReadU32(uint16_t reg, uint32_t* out) {
  uint8_t req[8];
  req[0] = kSlaveAddr;
  req[1] = 0x03;
  req[2] = static_cast<uint8_t>((reg >> 8) & 0xFF);
  req[3] = static_cast<uint8_t>(reg & 0xFF);
  req[4] = 0x00;
  req[5] = 0x02;
  const uint16_t reqCrc = crc16Modbus(req, 6);
  req[6] = static_cast<uint8_t>(reqCrc & 0xFF);
  req[7] = static_cast<uint8_t>((reqCrc >> 8) & 0xFF);

  for (uint8_t attempt = 0; attempt < 2; attempt++) {
    while (Serial.available()) {
      Serial.read();
    }
    setTx(true);
    Serial.write(req, sizeof(req));
    Serial.flush();
    setTx(false);

    uint8_t resp[9];
    size_t got = 0;
    const uint32_t start = millis();
    while (got < sizeof(resp) && millis() - start < kRxTimeoutMs) {
      if (Serial.available()) {
        resp[got++] = static_cast<uint8_t>(Serial.read());
        // Exception frames are 5 bytes: addr, fn|0x80, code, crc_lo, crc_hi
        if (got == 2 && (resp[1] & 0x80)) {
          while (got < 5 && millis() - start < kRxTimeoutMs) {
            if (Serial.available()) {
              resp[got++] = static_cast<uint8_t>(Serial.read());
            } else {
              delay(1);
            }
          }
          Serial.print("modbus exc reg=");
          Serial.print(reg);
          Serial.print(" code=");
          Serial.println(got >= 3 ? resp[2] : 0);
          break;
        }
      } else {
        delay(1);
      }
    }

    if (got >= 5 && (resp[1] & 0x80)) {
      delay(kInterReqMs);
      continue;
    }
    if (got < sizeof(resp)) {
      Serial.print("modbus timeout reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    if (resp[0] != kSlaveAddr || resp[1] != 0x03 || resp[2] != 4) {
      Serial.print("modbus hdr reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    const uint16_t rxCrc = static_cast<uint16_t>(resp[7]) |
                           (static_cast<uint16_t>(resp[8]) << 8);
    if (rxCrc != crc16Modbus(resp, 7)) {
      Serial.print("modbus crc reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    *out = (static_cast<uint32_t>(resp[3]) << 24) |
           (static_cast<uint32_t>(resp[4]) << 16) |
           (static_cast<uint32_t>(resp[5]) << 8) |
           static_cast<uint32_t>(resp[6]);
    return true;
  }
  return false;
}

static bool fc3ReadS32(uint16_t reg, int32_t* out) {
  uint32_t u = 0;
  if (!fc3ReadU32(reg, &u)) {
    return false;
  }
  *out = static_cast<int32_t>(u);
  return true;
}

static void pubFloat(const char* topic, float value, uint8_t decimals) {
  char payload[32];
  dtostrf(value, 0, decimals, payload);
  if (mqttPublish(topic, payload, kTelemetryRetain, kTelemetryQos)) {
    Serial.print(topic);
    Serial.print(' ');
    Serial.println(payload);
  }
}

void modbusPowerBegin() {
  busArmed = false;
  lastPollMs = 0;
}

void modbusPowerPoll() {
  if (!mqttConnected()) {
    return;
  }
  if (!busArmed) {
    armBus();
  }

  const uint32_t now = millis();
  if (lastPollMs != 0 && now - lastPollMs < kPollMs) {
    return;
  }
  lastPollMs = now == 0 ? 1 : now;

  int32_t pRaw = 0;
  if (fc3ReadS32(50536, &pRaw)) {
    pubFloat(kPowerTopic, static_cast<float>(pRaw) * 10.0f, 1);
  }
  delay(kInterReqMs);

  uint32_t u = 0;
  if (fc3ReadU32(50520, &u)) {
    pubFloat(kVoltageTopic, static_cast<float>(u) / 100.0f, 2);
  }
  delay(kInterReqMs);

  if (fc3ReadU32(50528, &u)) {
    pubFloat(kCurrentTopic, static_cast<float>(u) / 1000.0f, 3);
  } else {
    Serial.println("skip current_a");
  }
  delay(kInterReqMs);

  if (fc3ReadU32(50526, &u)) {
    pubFloat(kFrequencyTopic, static_cast<float>(u) / 100.0f, 2);
  }
  delay(kInterReqMs);

  if (fc3ReadU32(50770, &u)) {
    // CMT: Ea+ "Wh / 0.001" → eng = raw / 0.001 = raw * 1000 → Wh
    // LCD pair 2026-09-17: MQTT was 6.120 with *0.001; LCD 6120.8 kWh → need *1000
    pubFloat(kEnergyTopic, static_cast<float>(u) * 1000.0f, 0);
  } else {
    Serial.println("skip energy_wh");
  }
}
