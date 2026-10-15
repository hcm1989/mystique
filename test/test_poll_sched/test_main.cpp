#include <unity.h>

#include <energy_seed.h>
#include <poll_sched.h>

using namespace poll_sched;

void setUp() {}
void tearDown() {}

// Host model of modbusPowerPoll(): one action per call, each action is one
// blocking "transaction" with a start/end (so overlap can be checked).
struct Sim {
  Scheduler s;
  energy_seed::SeedWindow seed;
  energy_seed::EnergyFloor floor;
  bool energyDeferred = false;
  int pReads = 0, fulls = 0, powers = 0, energyPubs = 0, energyReads = 0;
  uint32_t busyUntil = 0;
  bool overlap = false;
  uint64_t lastWh = 0;
  bool anyWh = false;
  bool decrease = false;

  void energy(uint64_t c) {
    if (!seed.decided()) {
      energyDeferred = true;
      return;
    }
    energyReads++;
    uint64_t out = 0;
    if (floor.next(true, c, seed.hasSeed(), seed.seedWh(), &out)) {
      if (anyWh && out < lastWh) decrease = true;
      lastWh = out;
      anyWh = true;
      energyPubs++;
    }
  }

  Action step(uint32_t now, uint32_t busyMs, uint64_t c) {
    seed.tick(now, true);
    const bool ready = energyDeferred && seed.decided();
    const Action a = s.next(now, ready);
    if (a == kNone) return a;
    if (static_cast<int32_t>(busyUntil - now) > 0) overlap = true;
    busyUntil = now + busyMs;
    if (a == kFull) {
      fulls++;
      pReads++;
      energyDeferred = false;
      energy(c);
    } else if (a == kPower) {
      powers++;
      pReads++;
    } else if (a == kDeferredEnergy) {
      energyDeferred = false;
      energy(c);
    }
    return a;
  }
};

// Drive loop() every 10 ms like src/main.cpp; returns sim.
static void run(Sim& m, uint32_t start, uint32_t durMs, uint64_t c = 6288230ULL) {
  for (uint32_t t = 0; t <= durMs; t += 10) {
    const uint32_t now = start + t;
    if (static_cast<int32_t>(m.busyUntil - now) > 0) continue;  // blocked
    m.step(now, 0, c);
  }
}

static void test_first_call_is_full() {
  Scheduler s;
  TEST_ASSERT_EQUAL(kFull, s.next(5, false));
  TEST_ASSERT_EQUAL(kNone, s.next(6, false));
}

static void test_power_ticks_between_fulls() {
  Scheduler s;
  TEST_ASSERT_EQUAL(kFull, s.next(0, false));
  TEST_ASSERT_EQUAL(kNone, s.next(1999, false));
  TEST_ASSERT_EQUAL(kPower, s.next(2000, false));
  TEST_ASSERT_EQUAL(kNone, s.next(3999, false));
  TEST_ASSERT_EQUAL(kPower, s.next(4000, false));
  TEST_ASSERT_EQUAL(kPower, s.next(6000, false));
  TEST_ASSERT_EQUAL(kPower, s.next(8000, false));
  TEST_ASSERT_EQUAL(kNone, s.next(9999, false));
  TEST_ASSERT_EQUAL(kFull, s.next(10000, false));
}

static void test_full_every_10s_over_minute() {
  Sim m;
  m.seed.onConnect(0);
  m.seed.onMessage("6288000", 7);
  run(m, 0, 60000 - 10);
  TEST_ASSERT_EQUAL(6, m.fulls);
  TEST_ASSERT_EQUAL(24, m.powers);
  TEST_ASSERT_EQUAL(30, m.pReads);  // 30 power_w per minute
}

static void test_no_double_p_when_both_due() {
  Scheduler s;
  s.next(0, false);
  // 10 s: both power (+2 s steps) and full are due -> only full.
  for (uint32_t t = 2000; t < 10000; t += 2000) s.next(t, false);
  TEST_ASSERT_EQUAL(kFull, s.next(10000, false));
  TEST_ASSERT_EQUAL(kNone, s.next(10001, false));
  TEST_ASSERT_EQUAL(kNone, s.next(11999, false));
  TEST_ASSERT_EQUAL(kPower, s.next(12000, false));
  // Late loop: full overdue at 20500 with power also overdue -> one full.
  for (uint32_t t = 14000; t < 20000; t += 2000) s.next(t, false);
  TEST_ASSERT_EQUAL(kFull, s.next(20500, false));
  TEST_ASSERT_EQUAL(kNone, s.next(20510, false));
}

static void test_no_overlap_with_slow_transactions() {
  Sim m;
  m.seed.onConnect(0);
  m.seed.onMessage("6288000", 7);
  // Worst-case blocking: full 10.9 s, power 1.77 s.
  uint32_t now = 0;
  for (int i = 0; i < 200; i++) {
    m.seed.tick(now, true);
    const Action a = m.s.next(now, false);
    uint32_t busy = a == kFull ? 10930 : a == kPower ? 1770 : 10;
    if (a != kNone) {
      if (static_cast<int32_t>(m.busyUntil - now) > 0) m.overlap = true;
      m.busyUntil = now + busy;
      if (a == kFull) m.fulls++;
      if (a == kPower) m.powers++;
    }
    now += busy;  // blocking: next call only after this one returns
  }
  TEST_ASSERT_FALSE(m.overlap);
  TEST_ASSERT_TRUE(m.fulls > 0);
}

static void test_one_action_per_call() {
  Scheduler s;
  s.next(0, false);
  // Deferred energy ready and power due in the same call -> energy only.
  TEST_ASSERT_EQUAL(kDeferredEnergy, s.next(2000, true));
  TEST_ASSERT_EQUAL(kPower, s.next(2010, false));
  // Full due beats deferred energy (full reads energy itself).
  TEST_ASSERT_EQUAL(kFull, s.next(10000, true));
}

static void test_power_during_seed_window_energy_waits() {
  Sim m;
  m.seed.onConnect(0);  // subscribed, no retained message yet
  run(m, 0, 4990);      // inside 5 s window
  TEST_ASSERT_FALSE(m.seed.decided());
  TEST_ASSERT_EQUAL(1, m.fulls);
  TEST_ASSERT_EQUAL(2, m.powers);  // power at 2 s and 4 s
  TEST_ASSERT_EQUAL(0, m.energyPubs);
  TEST_ASSERT_TRUE(m.energyDeferred);
  run(m, 5000, 0);  // window times out -> deferred energy right away
  TEST_ASSERT_TRUE(m.seed.decided());
  TEST_ASSERT_EQUAL(1, m.energyPubs);
  TEST_ASSERT_FALSE(m.energyDeferred);
}

static void test_millis_wrap() {
  Scheduler s;
  const uint32_t t0 = 0xFFFFFFFFu - 2500u;
  TEST_ASSERT_EQUAL(kFull, s.next(t0, false));
  TEST_ASSERT_EQUAL(kNone, s.next(t0 + 1999u, false));
  TEST_ASSERT_EQUAL(kPower, s.next(t0 + 2000u, false));
  TEST_ASSERT_EQUAL(kNone, s.next(t0 + 3999u, false));  // wraps past 0
  TEST_ASSERT_EQUAL(kPower, s.next(t0 + 4000u, false));
  TEST_ASSERT_EQUAL(kPower, s.next(t0 + 6000u, false));
  TEST_ASSERT_EQUAL(kPower, s.next(t0 + 8000u, false));
  TEST_ASSERT_EQUAL(kFull, s.next(t0 + 10000u, false));
}

static void test_energy_cadence_and_guard_unchanged() {
  Sim m;
  m.seed.onConnect(0);
  m.seed.onMessage("6288500", 7);  // retained R above live C
  run(m, 0, 60000 - 10, 6288230ULL);
  TEST_ASSERT_EQUAL(6, m.energyPubs);  // ~10 s, not 2 s
  TEST_ASSERT_EQUAL(6, m.energyReads);
  TEST_ASSERT_EQUAL_UINT64(6288500ULL, m.lastWh);  // floor republished
  TEST_ASSERT_FALSE(m.decrease);
}

static void test_reset_restarts_with_full() {
  Scheduler s;
  s.next(0, false);
  s.next(2000, false);
  s.reset();
  TEST_ASSERT_EQUAL(kFull, s.next(2500, false));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_first_call_is_full);
  RUN_TEST(test_power_ticks_between_fulls);
  RUN_TEST(test_full_every_10s_over_minute);
  RUN_TEST(test_no_double_p_when_both_due);
  RUN_TEST(test_no_overlap_with_slow_transactions);
  RUN_TEST(test_one_action_per_call);
  RUN_TEST(test_power_during_seed_window_energy_waits);
  RUN_TEST(test_millis_wrap);
  RUN_TEST(test_energy_cadence_and_guard_unchanged);
  RUN_TEST(test_reset_restarts_with_full);
  return UNITY_END();
}
