// Tests for the v9 merge decisions: places where upstream's v9 behaviour and
// Edge's v8 behaviour were reconciled. Each test states which side it pins.

#include <unity.h>
#include <cstdint>

#include <OpenHaldexC6_Calculations.h>

extern float getLockTargetAdjustment();
extern uint8_t getLockTargetAdjustedValue(uint8_t value, bool invert);

static void reset(void)
{
  state.mode = MODE_5050;
  state.pedalThreshold = 0;
  extBtnForceMode = tcForceMode = hazardForceMode = false;
  extButtonForceModeFlag = tcForceModeFlag = hazardForceModeFlag = false;
  tcForceModeValue = hazardForceModeValue = extBtnForceModeValue = 2;
  forceModesPriority = 0;
  disengageUnderSpeed = 0;
  disengageAboveSpeed = 0;
  receivedPedalValue = 50.0f;
  receivedVehicleSpeed = 50;
  receivedHaldexEngagement = 77; // must never leak into the command
  haldexGeneration = 50;
  steeringScaleEnabled = false;
  haldexLearnTableValid = false;
  haldexLearnActive = false;
  lockTarget = 0.0f;
}

void setUp(void) { reset(); }
void tearDown(void) {}

// --- lock ramp: v9 %/s keys (web + BLE) map onto the one ms ramp -------------

void test_pct_rate_maps_to_ms(void)
{
  TEST_ASSERT_EQUAL_UINT16(1000, lockRampMsFromPctRate(100));
  TEST_ASSERT_EQUAL_UINT16(833, lockRampMsFromPctRate(120));   // the v9 default
  TEST_ASSERT_EQUAL_UINT16(200, lockRampMsFromPctRate(499));   // fastest rate that is still a ramp
}

void test_pct_rate_is_clamped_to_the_ble_range(void)
{
  TEST_ASSERT_EQUAL_UINT16_MESSAGE(1000, lockRampMsFromPctRate(0), "0 lands on the 1 s ceiling, never divides by zero");
  TEST_ASSERT_EQUAL_UINT16_MESSAGE(0, lockRampMsFromPctRate(60000), "huge rate is instant");
}

// R1-04 / R3-03 / R4-05: upstream's %/s key (web, BLE, backup import) can not
// set a release slower than the 1000 ms ceiling of the ms key and the NVS
// migration.
void test_pct_rate_caps_ramp_at_1000_ms(void)
{
  TEST_ASSERT_EQUAL_UINT16(1000, lockRampMsFromPctRate(5));    // upstream's slowest, was 20000 ms
  TEST_ASSERT_EQUAL_UINT16(1000, lockRampMsFromPctRate(99));
  TEST_ASSERT_EQUAL_UINT16(lockRampMsFromRate(5.0f), lockRampMsFromPctRate(5)); // same as the NVS migration
  for (uint16_t rate = 0; rate <= 600; rate++)
    TEST_ASSERT_TRUE_MESSAGE(lockRampMsFromPctRate(rate) <= 1000, "no rate gives more than 1000 ms");
}

// An instant release (0 ms) reads back as 500 %/s; writing that back keeps it
// instant instead of turning it into a 200 ms ramp.
void test_instant_release_survives_rate_round_trip(void)
{
  TEST_ASSERT_EQUAL_UINT16(500, lockPctRateFromRampMs(0));
  TEST_ASSERT_EQUAL_UINT16(0, lockRampMsFromPctRate(lockPctRateFromRampMs(0)));
  TEST_ASSERT_EQUAL_UINT16(0, lockRampMsFromPctRate(500));
  TEST_ASSERT_EQUAL_UINT16(1000, lockRampMsFromPctRate(lockPctRateFromRampMs(1000)));
}

void test_ramp_ms_reports_back_as_rate(void)
{
  TEST_ASSERT_EQUAL_UINT16(500, lockPctRateFromRampMs(0));     // instant reads as the ceiling
  TEST_ASSERT_EQUAL_UINT16(100, lockPctRateFromRampMs(1000));
  TEST_ASSERT_EQUAL_UINT16(499, lockPctRateFromRampMs(200));   // finite ramps stay under the instant value
  TEST_ASSERT_EQUAL_UINT16(499, lockPctRateFromRampMs(1));
  TEST_ASSERT_EQUAL_UINT16(200, lockRampMsFromPctRate(lockPctRateFromRampMs(199)));
  TEST_ASSERT_EQUAL_UINT16(5, lockPctRateFromRampMs(60000));   // clamps, never 0 %/s
}

void test_rate_round_trips_within_a_percent(void)
{
  for (uint16_t rate = 100; rate <= 500; rate += 7) // below 100 lands on the 1000 ms ceiling (100 %/s)
  {
    const uint16_t back = lockPctRateFromRampMs(lockRampMsFromPctRate(rate));
    const int d = (int)back - (int)rate;
    TEST_ASSERT_TRUE_MESSAGE(d >= -2 && d <= 2, "rate -> ms -> rate stays within rounding");
  }
}

void test_slow_release_ramp_slews_by_ms(void)
{
  // A 5 %/s release lands on the 1000 ms ceiling: falls 10 % in 100 ms, never snaps open.
  const float next = lockRateLimitStep(100.0f, 0.0f, 0, lockRampMsFromPctRate(5), 0.1f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, next);
}

// --- speed window applies to every lock path (upstream v9 behaviour) ---------
// Edge v8 let Expert and force modes bypass it; v9 gates all of them, so a
// disengage-under-speed cut-off holds regardless of how lock was requested.

void test_window_gates_passive_mode(void)
{
  disengageUnderSpeed = 30;
  receivedVehicleSpeed = 10;
  TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
  receivedVehicleSpeed = 40;
  TEST_ASSERT_TRUE(getLockTargetAdjustment() > 0.0f);
}

void test_window_gates_expert_mode(void)
{
  state.mode = MODE_EXPERT;
  disengageAboveSpeed = 100;
  receivedVehicleSpeed = 150;
  TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
}

void test_window_gates_forced_mode(void)
{
  tcForceMode = true;
  tcForceModeFlag = true;
  tcForceModeValue = MODE_5050;
  disengageUnderSpeed = 30;
  receivedVehicleSpeed = 5;
  TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
}

// --- Stock never mirrors engagement back as a command ------------------------

void test_stock_command_is_zero_not_mirrored_engagement(void)
{
  state.mode = MODE_STOCK;
  receivedHaldexEngagement = 77;
  TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f, getLockTargetAdjustment(), "Stock as a command is zero forced lock");
  TEST_ASSERT_EQUAL_INT_MESSAGE(-1, getForcedModeValue(), "no trigger -> no forced mode");
}

void test_forced_stock_wins_over_base_mode(void)
{
  // Effective mode Stock (trigger configured to Stock) must read as forced 0 so the
  // gateway passes frames through untouched.
  state.mode = MODE_5050;
  extBtnForceMode = true;
  extButtonForceModeFlag = true;
  extBtnForceModeValue = MODE_STOCK;
  TEST_ASSERT_EQUAL_INT(0, getForcedModeValue());
}

void test_forced_mode_needs_both_feature_and_flag(void)
{
  tcForceMode = false; // feature off
  tcForceModeFlag = true; // stray flag
  TEST_ASSERT_EQUAL_INT(-1, getForcedModeValue());
  tcForceMode = true;
  tcForceModeFlag = false; // feature on, flag clear
  TEST_ASSERT_EQUAL_INT(-1, getForcedModeValue());
}

int main(int, char **)
{
  UNITY_BEGIN();
  RUN_TEST(test_pct_rate_maps_to_ms);
  RUN_TEST(test_pct_rate_is_clamped_to_the_ble_range);
  RUN_TEST(test_ramp_ms_reports_back_as_rate);
  RUN_TEST(test_pct_rate_caps_ramp_at_1000_ms);
  RUN_TEST(test_instant_release_survives_rate_round_trip);
  RUN_TEST(test_rate_round_trips_within_a_percent);
  RUN_TEST(test_slow_release_ramp_slews_by_ms);
  RUN_TEST(test_window_gates_passive_mode);
  RUN_TEST(test_window_gates_expert_mode);
  RUN_TEST(test_window_gates_forced_mode);
  RUN_TEST(test_stock_command_is_zero_not_mirrored_engagement);
  RUN_TEST(test_forced_stock_wins_over_base_mode);
  RUN_TEST(test_forced_mode_needs_both_feature_and_flag);
  return UNITY_END();
}
