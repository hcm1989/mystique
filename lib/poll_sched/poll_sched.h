#pragma once

// v0.89 fast power: pure poll scheduler (no Arduino deps; host-testable).
// One decision per modbusPowerPoll() call => at most one kind of Modbus work
// per call, so transactions never overlap (all reads are blocking anyway).
//   kFull           every kFullMs: P,V,I,F,energy (unchanged v0.84 cycle).
//   kDeferredEnergy energy read once the v0.84 seed window closes (as before).
//   kPower          every kPowerMs: 50536 only. Skipped when kFull is due
//                   (the full cycle already reads P). Not gated by the seed
//                   window (power never was).
// All interval math is unsigned (now - last), so millis() wrap is safe.

#include <stdint.h>

namespace poll_sched {

static const uint32_t kFullMs = 10000;
static const uint32_t kPowerMs = 2000;

enum Action { kNone, kFull, kDeferredEnergy, kPower };

class Scheduler {
 public:
  // deferredEnergyReady: energy was deferred AND the seed window is decided.
  Action next(uint32_t nowMs, bool deferredEnergyReady);
  void reset() { started_ = false; }

 private:
  bool started_ = false;
  uint32_t lastFullMs_ = 0;
  uint32_t lastPowerMs_ = 0;
};

}  // namespace poll_sched
