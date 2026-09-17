#include "modbus_power.h"

#include "mqtt_contract.h"
#include "mqtt_status.h"

// Helder screen + freeze c205039
static const uint8_t kSlaveAddr = 1;
static const uint32_t kBaud = 19200;
static const uint16_t kRegActivePower = 50536;  // Sum Active Power P (S32, W/0.1)
static const uint16_t kRegCount = 2;
static const uint8_t kDeRePin = 0;  // GPIO0 DE+RE tied
static const uint32_t kPollMs = 10000;
static const uint32_t kRxTimeoutMs = 500;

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
  delayMicroseconds(50);
}

static void armBus() {
  if (busArmed) {
    return;
  }
  pinMode(kDeRePin, OUTPUT);
  setTx(false);  // receive idle
  Serial.flush();
  Serial.end();
  Serial.begin(kBaud, SERIAL_8N1);
  delay(20);
  busArmed = true;
  Serial.println("modbus bus armed DE/RE GPIO0 19200 8N1");
}

static bool readActivePowerW(float* outW) {
  uint8_t req[8];
  req[0] = kSlaveAddr;
  req[1] = 0x03;
  req[2] = static_cast<uint8_t>((kRegActivePower >> 8) & 0xFF);
  req[3] = static_cast<uint8_t>(kRegActivePower & 0xFF);
  req[4] = 0x00;
  req[5] = static_cast<uint8_t>(kRegCount);
  const uint16_t reqCrc = crc16Modbus(req, 6);
  req[6] = static_cast<uint8_t>(reqCrc & 0xFF);
  req[7] = static_cast<uint8_t>((reqCrc >> 8) & 0xFF);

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
    } else {
      delay(1);
    }
  }
  if (got < sizeof(resp)) {
    Serial.println("modbus timeout");
    return false;
  }
  if (resp[0] != kSlaveAddr || resp[1] != 0x03 || resp[2] != 4) {
    Serial.println("modbus bad header");
    return false;
  }
  const uint16_t rxCrc = static_cast<uint16_t>(resp[7]) |
                         (static_cast<uint16_t>(resp[8]) << 8);
  if (rxCrc != crc16Modbus(resp, 7)) {
    Serial.println("modbus crc fail");
    return false;
  }

  const int32_t raw = (static_cast<int32_t>(resp[3]) << 24) |
                      (static_cast<int32_t>(resp[4]) << 16) |
                      (static_cast<int32_t>(resp[5]) << 8) |
                      static_cast<int32_t>(resp[6]);
  *outW = static_cast<float>(raw) * 10.0f  // Helder LCD pair 3.7W vs 0.37kW: LSB=10 W (was /10);
  return true;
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

  float watts = 0;
  if (!readActivePowerW(&watts)) {
    return;
  }

  char payload[32];
  dtostrf(watts, 0, 1, payload);
  if (mqttPublish(kPowerTopic, payload, kPowerRetain, kPowerQos)) {
    Serial.print("power_w ");
    Serial.println(payload);
  }
}
