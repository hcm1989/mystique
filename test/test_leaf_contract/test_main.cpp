#include <leaf_contract.h>
#include <unity.h>

using namespace leaf_contract;

void setUp() {}
void tearDown() {}

static void test_power_matches_lcd_pair() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 370.0f, apply(kPower, 37));
  TEST_ASSERT_EQUAL_UINT16(50536, kPower.reg);
}

static void test_voltage_current_frequency_factors() {
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, apply(kVoltage, 100));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, apply(kCurrent, 1000));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, apply(kFrequency, 100));
}

static void test_energy_coarse_is_whole_kwh_times_1000() {
  TEST_ASSERT_EQUAL_UINT64(6120000ull, energyWhCoarse(6120));
}

static void test_energy_fine_matches_bench() {
  TEST_ASSERT_EQUAL_UINT64(6288230ull, energyWhFine(6288, 2308));
  TEST_ASSERT_EQUAL_UINT16(25987, kEnergyEaReg);
  TEST_ASSERT_EQUAL_UINT16(50770, kEnergyCoarseReg);
}

static void test_topics_keep_the_prefix() {
  TEST_ASSERT_EQUAL_STRING("qe/asteroid-m/mystique/power_w", kPower.topic);
  TEST_ASSERT_EQUAL_STRING("qe/asteroid-m/mystique/voltage_v", kVoltage.topic);
  TEST_ASSERT_EQUAL_STRING("qe/asteroid-m/mystique/current_a", kCurrent.topic);
  TEST_ASSERT_EQUAL_STRING("qe/asteroid-m/mystique/frequency_hz", kFrequency.topic);
  TEST_ASSERT_EQUAL_STRING("qe/asteroid-m/mystique/energy_wh", kEnergyTopic);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_power_matches_lcd_pair);
  RUN_TEST(test_voltage_current_frequency_factors);
  RUN_TEST(test_energy_coarse_is_whole_kwh_times_1000);
  RUN_TEST(test_energy_fine_matches_bench);
  RUN_TEST(test_topics_keep_the_prefix);
  return UNITY_END();
}
