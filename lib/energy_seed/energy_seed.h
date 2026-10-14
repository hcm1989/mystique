#pragma once

// v0.84 reboot guard: pure seed + floor logic (no Arduino deps; host-testable).
// Seed the energy_wh no-decrease floor from our own retained value R on
// qe/asteroid-m/mystique/energy_wh. See E03 paper (v0.84 reboot guard).

#include <stddef.h>
#include <stdint.h>

namespace energy_seed {

static const uint32_t kSeedWindowMs = 5000;
static const uint64_t kSeedSpanWh = 999;  // whole 25989 residual span
static const size_t kMaxPayloadDigits = 12;
// Windows that end without a decision (drop/close before message or timeout,
// e.g. an oversized retained payload makes the MQTT lib close). After this
// many, decide "no seed" and never resubscribe this boot.
static const uint8_t kMaxUndecidedWindows = 2;

// Accept only 1..12 ASCII digits, no sign/decimal/space, nonzero, fits uint64.
bool parseRetainedWh(const char* payload, size_t len, uint64_t* out);

// Once-per-boot subscribe window. Driven by the MQTT layer.
class SeedWindow {
 public:
  enum State { kIdle, kWaiting, kDecided };

  // Call on every successful MQTT connect. Returns true => subscribe now.
  // A connect while still waiting counts the previous window as undecided.
  bool onConnect(uint32_t nowMs);
  // Call on every message for the energy topic. Ignored unless waiting.
  void onMessage(const char* payload, size_t len);
  // Call every loop. Disconnected while waiting => back to idle (retry on
  // next connect). Connected and 5 s elapsed => decide "no seed".
  void tick(uint32_t nowMs, bool connected);
  // True once after a decision made while subscribed => unsubscribe now.
  bool takeUnsubscribe();

  bool decided() const { return state_ == kDecided; }
  bool hasSeed() const { return hasSeed_; }
  uint64_t seedWh() const { return seedWh_; }
  State state() const { return state_; }
  uint8_t undecidedWindows() const { return undecided_; }

 private:
  void decide(bool has, uint64_t wh);
  bool endUndecided();  // true => gave up (decided "no seed")
  State state_ = kIdle;
  uint32_t startMs_ = 0;
  bool hasSeed_ = false;
  uint64_t seedWh_ = 0;
  bool needUnsub_ = false;
  uint8_t undecided_ = 0;
};

// No-decrease floor. Call once per 10 s energy cycle after the window closed.
class EnergyFloor {
 public:
  // haveC: a live candidate C exists this cycle (today's rules unchanged).
  // No live candidate => returns false (publish nothing), floor or not.
  // hasR/R: the seed decision. Returns true and sets *out if something must
  // be published; *out is never below the floor.
  bool next(bool haveC, uint64_t c, bool hasR, uint64_t r, uint64_t* out);
  bool hasFloor() const { return hasFloor_; }
  uint64_t floorWh() const { return floor_; }

 private:
  bool hasFloor_ = false;
  uint64_t floor_ = 0;
};

}  // namespace energy_seed
