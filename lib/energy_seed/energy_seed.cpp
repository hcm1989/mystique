#include "energy_seed.h"

namespace energy_seed {

bool parseRetainedWh(const char* payload, size_t len, uint64_t* out) {
  if (payload == nullptr || len == 0 || len > kMaxPayloadDigits) {
    return false;
  }
  uint64_t v = 0;
  for (size_t i = 0; i < len; i++) {
    const char ch = payload[i];
    if (ch < '0' || ch > '9') {
      return false;
    }
    const uint64_t d = static_cast<uint64_t>(ch - '0');
    if (v > (UINT64_MAX - d) / 10) {
      return false;  // unreachable with 12 digits; kept as a guard
    }
    v = v * 10 + d;
  }
  if (v == 0) {
    return false;
  }
  *out = v;
  return true;
}

bool SeedWindow::onConnect(uint32_t nowMs) {
  if (state_ == kDecided) {
    return false;  // never resubscribe this boot
  }
  if (state_ == kWaiting && endUndecided()) {
    return false;
  }
  state_ = kWaiting;
  startMs_ = nowMs;
  return true;
}

void SeedWindow::onMessage(const char* payload, size_t len) {
  if (state_ != kWaiting) {
    return;
  }
  uint64_t v = 0;
  const bool ok = parseRetainedWh(payload, len, &v);
  decide(ok, ok ? v : 0);
}

void SeedWindow::tick(uint32_t nowMs, bool connected) {
  if (state_ != kWaiting) {
    return;
  }
  if (!connected) {
    if (!endUndecided()) {
      state_ = kIdle;  // retry window on next connect
    }
    return;
  }
  if (static_cast<uint32_t>(nowMs - startMs_) >= kSeedWindowMs) {
    decide(false, 0);
  }
}

bool SeedWindow::endUndecided() {
  undecided_++;
  if (undecided_ < kMaxUndecidedWindows) {
    return false;
  }
  decide(false, 0);
  needUnsub_ = false;  // not connected: subscription died with the session
  return true;
}

bool SeedWindow::takeUnsubscribe() {
  const bool u = needUnsub_;
  needUnsub_ = false;
  return u;
}

void SeedWindow::decide(bool has, uint64_t wh) {
  state_ = kDecided;
  hasSeed_ = has;
  seedWh_ = wh;
  needUnsub_ = true;
}

bool EnergyFloor::next(bool haveC, uint64_t c, bool hasR, uint64_t r, uint64_t* out) {
  if (!haveC) {
    return false;  // no live reading: publish nothing (dead bus must look stale)
  }
  if (!hasFloor_) {
    if (hasR && r >= c && r - c <= kSeedSpanWh) {
      floor_ = r;
    } else {
      floor_ = c;  // no seed, R < C, or R > C+999
    }
    hasFloor_ = true;
    *out = floor_;
    return true;
  }
  if (c >= floor_) {
    floor_ = c;
  }
  *out = floor_;  // live C below floor: republish floor
  return true;
}

}  // namespace energy_seed
