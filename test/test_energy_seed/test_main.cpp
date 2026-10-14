#include <string.h>
#include <unity.h>

#include <energy_seed.h>

using namespace energy_seed;

static const uint64_t C = 6288230ULL;

void setUp() {}
void tearDown() {}

static bool parse(const char* s, uint64_t* v) { return parseRetainedWh(s, strlen(s), v); }

static void test_parse_valid() {
  uint64_t v = 0;
  TEST_ASSERT_TRUE(parse("6288230", &v));
  TEST_ASSERT_EQUAL_UINT64(6288230ULL, v);
  TEST_ASSERT_TRUE(parse("1", &v));
  TEST_ASSERT_EQUAL_UINT64(1ULL, v);
  TEST_ASSERT_TRUE(parse("999999999999", &v));
  TEST_ASSERT_EQUAL_UINT64(999999999999ULL, v);
}

static void test_parse_junk() {
  uint64_t v = 42;
  const char* junk[] = {"", "0", "000", "-1", "+1", "12.5", " 123", "123 ", "abc",
                        "12a", "1234567890123", "18446744073709551616",
                        "99999999999999999999"};
  for (size_t i = 0; i < sizeof(junk) / sizeof(junk[0]); i++) {
    TEST_ASSERT_FALSE_MESSAGE(parse(junk[i], &v), junk[i]);
  }
  TEST_ASSERT_FALSE(parseRetainedWh(nullptr, 3, &v));
  TEST_ASSERT_EQUAL_UINT64(42ULL, v);
}

static uint64_t first(bool hasR, uint64_t r, uint64_t c) {
  EnergyFloor f;
  uint64_t out = 0;
  TEST_ASSERT_TRUE(f.next(true, c, hasR, r, &out));
  TEST_ASSERT_EQUAL_UINT64(out, f.floorWh());
  return out;
}

static void test_r_none() { TEST_ASSERT_EQUAL_UINT64(C, first(false, 0, C)); }
static void test_r_equal_c() { TEST_ASSERT_EQUAL_UINT64(C, first(true, C, C)); }
static void test_r_in_span() { TEST_ASSERT_EQUAL_UINT64(C + 500, first(true, C + 500, C)); }
static void test_r_c_plus_999() { TEST_ASSERT_EQUAL_UINT64(C + 999, first(true, C + 999, C)); }
static void test_r_below_c() { TEST_ASSERT_EQUAL_UINT64(C, first(true, C - 1, C)); }
static void test_r_c_plus_1000() { TEST_ASSERT_EQUAL_UINT64(C, first(true, C + 1000, C)); }

static void test_no_c_no_floor_publishes_nothing() {
  EnergyFloor f;
  uint64_t out = 7;
  TEST_ASSERT_FALSE(f.next(false, 0, true, C, &out));
  TEST_ASSERT_FALSE(f.next(false, 0, false, 0, &out));
  TEST_ASSERT_FALSE(f.hasFloor());
}

static void test_republish_then_catch_up() {
  const uint64_t coarse = 6288000ULL, r = 6288230ULL;
  EnergyFloor f;
  uint64_t out = 0;
  TEST_ASSERT_TRUE(f.next(true, coarse, true, r, &out));
  TEST_ASSERT_EQUAL_UINT64(r, out);
  TEST_ASSERT_TRUE(f.next(true, coarse, true, r, &out));
  TEST_ASSERT_EQUAL_UINT64(r, out);
  TEST_ASSERT_FALSE(f.next(false, 0, true, r, &out));  // no C: nothing
  TEST_ASSERT_TRUE(f.next(true, r, true, r, &out));
  TEST_ASSERT_EQUAL_UINT64(r, out);
  TEST_ASSERT_TRUE(f.next(true, 6288240ULL, true, r, &out));
  TEST_ASSERT_EQUAL_UINT64(6288240ULL, out);
  TEST_ASSERT_TRUE(f.next(true, 6288235ULL, true, r, &out));
  TEST_ASSERT_EQUAL_UINT64(6288240ULL, out);
}

static void test_floor_set_no_candidate_no_publish() {
  EnergyFloor f;
  uint64_t out = 0;
  TEST_ASSERT_TRUE(f.next(true, C, true, C + 100, &out));
  out = 1;
  TEST_ASSERT_FALSE(f.next(false, 0, true, C + 100, &out));
  TEST_ASSERT_FALSE(f.next(false, 0, false, 0, &out));
  TEST_ASSERT_EQUAL_UINT64(1ULL, out);
  TEST_ASSERT_EQUAL_UINT64(C + 100, f.floorWh());
}

static void test_never_below_floor_without_seed() {
  EnergyFloor f;
  uint64_t out = 0;
  f.next(true, C, false, 0, &out);
  f.next(true, C - 1, false, 0, &out);
  TEST_ASSERT_EQUAL_UINT64(C, out);
}

static void test_window_message() {
  SeedWindow w;
  TEST_ASSERT_TRUE(w.onConnect(1000));
  w.tick(2000, true);
  TEST_ASSERT_FALSE(w.decided());
  w.onMessage("6288230", 7);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_TRUE(w.hasSeed());
  TEST_ASSERT_EQUAL_UINT64(6288230ULL, w.seedWh());
  TEST_ASSERT_TRUE(w.takeUnsubscribe());
  TEST_ASSERT_FALSE(w.takeUnsubscribe());
  w.onMessage("9999999", 7);
  TEST_ASSERT_EQUAL_UINT64(6288230ULL, w.seedWh());
  TEST_ASSERT_FALSE(w.onConnect(9000));
}

static void test_window_junk_is_no_seed() {
  SeedWindow w;
  w.onConnect(0);
  w.onMessage("12.5", 4);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
  TEST_ASSERT_TRUE(w.takeUnsubscribe());
}

static void test_window_timeout() {
  SeedWindow w;
  w.tick(100, true);
  TEST_ASSERT_FALSE(w.decided());
  w.onConnect(1000);
  w.tick(5999, true);
  TEST_ASSERT_FALSE(w.decided());
  w.tick(6000, true);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
  TEST_ASSERT_TRUE(w.takeUnsubscribe());
  TEST_ASSERT_FALSE(w.onConnect(7000));
}

static void test_window_timeout_millis_wrap() {
  SeedWindow w;
  w.onConnect(0xFFFFF000u);
  w.tick(0x00000387u, true);
  TEST_ASSERT_FALSE(w.decided());
  w.tick(0x00000388u, true);
  TEST_ASSERT_TRUE(w.decided());
}

static void test_window_reconnect_during_window() {
  SeedWindow w;
  TEST_ASSERT_TRUE(w.onConnect(1000));
  w.tick(3000, false);
  TEST_ASSERT_EQUAL(SeedWindow::kIdle, w.state());
  TEST_ASSERT_FALSE(w.takeUnsubscribe());
  w.tick(20000, false);
  TEST_ASSERT_FALSE(w.decided());
  TEST_ASSERT_TRUE(w.onConnect(20000));
  w.tick(24999, true);
  TEST_ASSERT_FALSE(w.decided());
  w.onMessage("6288230", 7);
  TEST_ASSERT_TRUE(w.hasSeed());
}

static void test_window_reconnect_without_tick() {
  SeedWindow w;
  w.onConnect(1000);
  TEST_ASSERT_TRUE(w.onConnect(50000));
  w.tick(54000, true);
  TEST_ASSERT_FALSE(w.decided());
  w.tick(55000, true);
  TEST_ASSERT_TRUE(w.decided());
}

static void test_parse_embedded_nul_rejected() {
  uint64_t v = 7;
  const char buf[] = {'1', '2', '\0', 'a', 'b', 'c'};
  TEST_ASSERT_FALSE(parseRetainedWh(buf, 6, &v));
  const char nul2[] = {'1', '2', '\0', '3'};
  TEST_ASSERT_FALSE(parseRetainedWh(nul2, 4, &v));
  TEST_ASSERT_EQUAL_UINT64(7ULL, v);
  SeedWindow w;
  w.onConnect(0);
  w.onMessage(buf, 6);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
}

static void test_parse_length_exact_digits() {
  uint64_t v = 0;
  // Length-bounded: bytes past length are not read (no NUL terminator needed).
  const char buf[] = {'6', '2', '8', '8', '2', '3', '0', 'X', 'Y'};
  TEST_ASSERT_TRUE(parseRetainedWh(buf, 7, &v));
  TEST_ASSERT_EQUAL_UINT64(6288230ULL, v);
  const char twelve[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '1', '2'};
  TEST_ASSERT_TRUE(parseRetainedWh(twelve, 12, &v));
  TEST_ASSERT_EQUAL_UINT64(123456789012ULL, v);
}

static void test_two_undecided_windows_give_up_by_drop() {
  SeedWindow w;
  TEST_ASSERT_TRUE(w.onConnect(0));
  w.tick(100, false);  // lib close() (oversized retain) before decision
  TEST_ASSERT_FALSE(w.decided());
  TEST_ASSERT_EQUAL_UINT8(1, w.undecidedWindows());
  TEST_ASSERT_TRUE(w.onConnect(3000));
  w.tick(3100, false);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
  TEST_ASSERT_FALSE(w.takeUnsubscribe());  // session already gone
  TEST_ASSERT_FALSE(w.onConnect(6000));    // no third subscribe
  w.onMessage("6288230", 7);
  TEST_ASSERT_FALSE(w.hasSeed());
}

static void test_two_undecided_windows_give_up_by_reconnect() {
  // Drops not observed by tick (WiFi down skips loop): counted at reconnect.
  SeedWindow w;
  TEST_ASSERT_TRUE(w.onConnect(0));
  TEST_ASSERT_TRUE(w.onConnect(3000));
  TEST_ASSERT_FALSE(w.onConnect(6000));  // 2nd undecided -> give up
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
  TEST_ASSERT_FALSE(w.onConnect(9000));
}

static void test_one_undecided_then_decided() {
  SeedWindow w;
  TEST_ASSERT_TRUE(w.onConnect(0));
  w.tick(100, false);
  TEST_ASSERT_TRUE(w.onConnect(3000));
  w.onMessage("6288230", 7);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_TRUE(w.hasSeed());
  TEST_ASSERT_EQUAL_UINT64(6288230ULL, w.seedWh());
  TEST_ASSERT_TRUE(w.takeUnsubscribe());
  TEST_ASSERT_FALSE(w.onConnect(9000));
}

static void test_one_undecided_then_timeout() {
  SeedWindow w;
  w.onConnect(0);
  w.tick(100, false);
  w.onConnect(3000);
  w.tick(8000, true);
  TEST_ASSERT_TRUE(w.decided());
  TEST_ASSERT_FALSE(w.hasSeed());
  TEST_ASSERT_TRUE(w.takeUnsubscribe());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_parse_valid);
  RUN_TEST(test_parse_junk);
  RUN_TEST(test_r_none);
  RUN_TEST(test_r_equal_c);
  RUN_TEST(test_r_in_span);
  RUN_TEST(test_r_c_plus_999);
  RUN_TEST(test_r_below_c);
  RUN_TEST(test_r_c_plus_1000);
  RUN_TEST(test_no_c_no_floor_publishes_nothing);
  RUN_TEST(test_republish_then_catch_up);
  RUN_TEST(test_floor_set_no_candidate_no_publish);
  RUN_TEST(test_never_below_floor_without_seed);
  RUN_TEST(test_window_message);
  RUN_TEST(test_window_junk_is_no_seed);
  RUN_TEST(test_window_timeout);
  RUN_TEST(test_window_timeout_millis_wrap);
  RUN_TEST(test_window_reconnect_during_window);
  RUN_TEST(test_window_reconnect_without_tick);
  RUN_TEST(test_parse_embedded_nul_rejected);
  RUN_TEST(test_parse_length_exact_digits);
  RUN_TEST(test_two_undecided_windows_give_up_by_drop);
  RUN_TEST(test_two_undecided_windows_give_up_by_reconnect);
  RUN_TEST(test_one_undecided_then_decided);
  RUN_TEST(test_one_undecided_then_timeout);
  return UNITY_END();
}
