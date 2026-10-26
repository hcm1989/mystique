#include "modbus_power.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"

#include <energy_seed.h>
#include <poll_sched.h>

static const uint8_t kSlaveAddr = 1;
static const uint32_t kBaud = 19200;
static const uint8_t kDeRePin = 0;
static const uint32_t kRxTimeoutMs = 800;
static const uint16_t kInterReqMs = 80;

static bool busArmed = false;
// v0.89: power-only 50536 every 2 s; full cycle every 10 s (poll_sched.h).
static poll_sched::Scheduler sched;

// Energy gate state (RAM only, reset on boot). v0.84: the floor is seeded
// from the retained energy_wh (see energy_seed.h); never publish below it.
static energy_seed::EnergyFloor energyFloor;
static bool fineVerified = false;
static bool energyDeferred = false;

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

// FC3 read of `count` (1..3) holding registers into words[]. Read-only: FC3 only.
// Returns true on ok. On fail, logs reg + reason (timeout/exc/hdr/crc).
static bool fc3ReadWords(uint16_t reg, uint8_t count, uint16_t* words) {
  uint8_t req[8];
  req[0] = kSlaveAddr;
  req[1] = 0x03;
  req[2] = static_cast<uint8_t>((reg >> 8) & 0xFF);
  req[3] = static_cast<uint8_t>(reg & 0xFF);
  req[4] = 0x00;
  req[5] = count;
  const uint16_t reqCrc = crc16Modbus(req, 6);
  req[6] = static_cast<uint8_t>(reqCrc & 0xFF);
  req[7] = static_cast<uint8_t>((reqCrc >> 8) & 0xFF);
  const size_t respLen = 5 + 2 * static_cast<size_t>(count);

  for (uint8_t attempt = 0; attempt < 2; attempt++) {
    while (Serial.available()) {
      Serial.read();
    }
    // v1.38f (d): drain pending log text before DE/RE goes HIGH, so it never
    // reaches the RS485 bus ahead of the FC3 frame.
    Serial.flush();
    setTx(true);
    Serial.write(req, sizeof(req));
    Serial.flush();
    setTx(false);

    uint8_t resp[11];
    size_t got = 0;
    const uint32_t start = millis();
    while (got < respLen && millis() - start < kRxTimeoutMs) {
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
    if (got < respLen) {
      Serial.print("modbus timeout reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    if (resp[0] != kSlaveAddr || resp[1] != 0x03 || resp[2] != 2 * count) {
      Serial.print("modbus hdr reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    const uint16_t rxCrc = static_cast<uint16_t>(resp[respLen - 2]) |
                           (static_cast<uint16_t>(resp[respLen - 1]) << 8);
    if (rxCrc != crc16Modbus(resp, respLen - 2)) {
      Serial.print("modbus crc reg=");
      Serial.println(reg);
      delay(kInterReqMs);
      continue;
    }
    for (uint8_t i = 0; i < count; i++) {
      words[i] = static_cast<uint16_t>((resp[3 + 2 * i] << 8) | resp[4 + 2 * i]);
    }
    return true;
  }
  return false;
}

// U32 high-word-first.
static bool fc3ReadU32(uint16_t reg, uint32_t* out) {
  uint16_t w[2];
  if (!fc3ReadWords(reg, 2, w)) {
    return false;
  }
  *out = (static_cast<uint32_t>(w[0]) << 16) | w[1];
  return true;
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

// Integer Wh text (no float: float32 loses Wh precision above ~16.7 MWh).
// haveC=false: no live candidate this cycle -> publish nothing (as be1afbe).
static void pubEnergyWh(bool haveC, uint64_t c) {
  bool hasR = false;
  uint64_t r = 0;
  if (!mqttEnergySeedDecided(&hasR, &r)) {
    return;  // seed window still open: no energy publish
  }
  uint64_t wh = 0;
  if (!energyFloor.next(haveC, c, hasR, r, &wh)) {
    Serial.println("skip energy_wh");
    return;
  }
  if (haveC && wh != c) {
    Serial.println("energy_wh below floor, republish floor");
  }
  char payload[24];
  snprintf(payload, sizeof(payload), "%llu", static_cast<unsigned long long>(wh));
  if (mqttPublish(kEnergyTopic, payload, kTelemetryRetain, kTelemetryQos)) {
    Serial.print(kEnergyTopic);
    Serial.print(' ');
    Serial.println(payload);
  }
}

// Coarse fallback: 50770 Ea+ U32 whole kWh ("Wh / 0.001" -> raw * 1000 Wh).
// LCD pair 2026-09-17: LCD 6120.8 kWh -> *1000.
static bool readEnergyCoarseWh(uint64_t* wh) {
  uint32_t u = 0;
  if (!fc3ReadU32(50770, &u)) {
    return false;
  }
  *wh = static_cast<uint64_t>(u) * 1000ULL;
  return true;
}

// Finer energy: ONE atomic FC3 at 25987 x3 (CMT 2022-11):
//   25987 Ea+  U32 "Wh / 0.001" (whole kWh, same as 50770)
//   25989 rEa+ U16 "Wh / 10"    (residual, raw / 10 Wh)
// Bench 2026-10-10: 0000 1890 0904 -> Ea+ 6288, rEa+ 2308 -> 6288230 Wh (LCD 6288.2).
static void pollEnergy() {
  bool hasR = false;
  uint64_t r = 0;
  if (!mqttEnergySeedDecided(&hasR, &r)) {
    energyDeferred = true;  // read + publish as soon as the window closes
    return;
  }
  uint16_t w[3];
  if (!fc3ReadWords(25987, 3, w)) {
    uint64_t coarse = 0;
    if (readEnergyCoarseWh(&coarse)) {
      pubEnergyWh(true, coarse);
    } else {
      pubEnergyWh(false, 0);
    }
    return;
  }
  const uint32_t ea = (static_cast<uint32_t>(w[0]) << 16) | w[1];
  const uint64_t fine = static_cast<uint64_t>(ea) * 1000ULL + w[2] / 10;

  if (!fineVerified) {
    // First finer sample after boot: cross-check against 50770.
    delay(kInterReqMs);
    uint64_t coarse = 0;
    if (!readEnergyCoarseWh(&coarse)) {
      Serial.println("energy_wh verify read failed");
      pubEnergyWh(false, 0);
      return;
    }
    if (fine < coarse || fine - coarse > 999) {
      Serial.println("energy_wh fine mismatch, using 50770");
      pubEnergyWh(true, coarse);
      return;
    }
    fineVerified = true;
  }
  pubEnergyWh(true, fine);
}

void modbusPowerBegin() {
  busArmed = false;
  sched.reset();
}

static void readPublishPower() {
  int32_t pRaw = 0;
  if (fc3ReadS32(50536, &pRaw)) {
    pubFloat(kPowerTopic, static_cast<float>(pRaw) * 10.0f, 1);
  }
}

void modbusPowerPoll() {
  if (!mqttConnected()) {
    return;
  }
  if (!busArmed) {
    armBus();
  }

  bool hasR = false;
  uint64_t r = 0;
  const bool deferredReady = energyDeferred && mqttEnergySeedDecided(&hasR, &r);
  switch (sched.next(millis(), deferredReady)) {
    case poll_sched::kNone:
      return;
    case poll_sched::kDeferredEnergy:
      energyDeferred = false;
      pollEnergy();
      return;
    case poll_sched::kPower:
      readPublishPower();
      delay(kInterReqMs);
      return;
    case poll_sched::kFull:
      break;
  }
  energyDeferred = false;

  readPublishPower();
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

  pollEnergy();
}
