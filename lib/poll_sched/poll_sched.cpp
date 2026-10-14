#include "poll_sched.h"

namespace poll_sched {

Action Scheduler::next(uint32_t nowMs, bool deferredEnergyReady) {
  if (!started_ || nowMs - lastFullMs_ >= kFullMs) {
    started_ = true;
    lastFullMs_ = nowMs;
    lastPowerMs_ = nowMs;  // full cycle reads P: next power-only tick +2 s
    return kFull;
  }
  if (deferredEnergyReady) {
    return kDeferredEnergy;
  }
  if (nowMs - lastPowerMs_ >= kPowerMs) {
    lastPowerMs_ = nowMs;
    return kPower;
  }
  return kNone;
}

}  // namespace poll_sched
