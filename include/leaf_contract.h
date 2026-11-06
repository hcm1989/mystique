#pragma once

// One list of Countis leaves. Scales are integer rationals (multiply, then
// divide). A CMT label such as "Wh / 0.001" is not a scale.

#include <stdint.h>

namespace leaf_contract {

struct SimpleLeaf {
  const char* topic;
  const char* name;
  const char* unit;
  uint16_t reg;
  int32_t mul;
  int32_t div;
  uint8_t decimals;
};

inline float apply(const SimpleLeaf& leaf, int32_t raw) {
  return (static_cast<float>(raw) * static_cast<float>(leaf.mul)) /
         static_cast<float>(leaf.div);
}

static constexpr SimpleLeaf kPower = {"qe/asteroid-m/mystique/power_w", "power_w", "W", 50536, 10, 1, 1};
static constexpr SimpleLeaf kVoltage = {"qe/asteroid-m/mystique/voltage_v", "voltage_v", "V", 50520, 1, 100, 2};
static constexpr SimpleLeaf kCurrent = {"qe/asteroid-m/mystique/current_a", "current_a", "A", 50528, 1, 1000, 3};
static constexpr SimpleLeaf kFrequency = {"qe/asteroid-m/mystique/frequency_hz", "frequency_hz", "Hz", 50526, 1, 100, 2};

static constexpr uint16_t kEnergyEaReg = 25987;
static constexpr uint16_t kEnergyResidualReg = 25989;
static constexpr uint16_t kEnergyCoarseReg = 50770;
static constexpr uint8_t kEnergyEaWords = 3;
static constexpr uint32_t kEnergyKwhToWh = 1000;
static constexpr uint32_t kEnergyResidualDiv = 10;
static constexpr char kEnergyTopic[] = "qe/asteroid-m/mystique/energy_wh";

constexpr uint64_t energyWhCoarse(uint32_t eaWholeKwh) {
  return static_cast<uint64_t>(eaWholeKwh) * kEnergyKwhToWh;
}

constexpr uint64_t energyWhFine(uint32_t eaWholeKwh, uint16_t residualRaw) {
  return energyWhCoarse(eaWholeKwh) +
         static_cast<uint64_t>(residualRaw) / kEnergyResidualDiv;
}

static_assert(kPower.mul == 10 && kPower.div == 1, "power_w is raw*10");
static_assert((37 * kPower.mul) / kPower.div == 370, "LCD 0.37 kW is 370 W");
static_assert(kVoltage.mul == 1 && kVoltage.div == 100, "voltage_v is raw/100");
static_assert(kCurrent.mul == 1 && kCurrent.div == 1000, "current_a is raw/1000");
static_assert(kFrequency.mul == 1 && kFrequency.div == 100, "frequency_hz is raw/100");
static_assert(kEnergyEaReg + (kEnergyEaWords - 1) == kEnergyResidualReg,
              "rEa+ is the third word of the Ea+ read");
static_assert(energyWhCoarse(6120) == 6120000ull, "LCD 6120.8 kWh uses whole kWh * 1000");
static_assert(energyWhFine(6288, 2308) == 6288230ull, "bench Ea+ 6288 rEa+ 2308");

}
