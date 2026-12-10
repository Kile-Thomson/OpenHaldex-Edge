// Tests for the Long Learn seams and the Danger Zone ceiling
// (src/OpenHaldexC6_Calculations.cpp): scoreLearnTable (V11.00.7 smoothness
// score), longLearnStopIfMoving and startLongLearn refusals (Edge speed
// interlock), and bpkEffectiveCeilingNm.
//
// The old ll_compare_points / ll_compare_curves / ll_judge tests were removed:
// upstream V11.00.7 rebuilt Long Learn and that logic no longer exists.

#include <unity.h>
#include <cstdint>
#include <cstring>

#include <OpenHaldexC6_Calculations.h>

static void resetLongLearn(void)
{
  longLearnActive = false;
  longLearnCancel = false;
  longLearnMoved = false;
  haldexLearnActive = false;
  haldexLearnCancel = false;
  hasCANChassis = false;
  receivedVehicleSpeed = 0;
  haldexGeneration = 4;
}

void setUp(void) { resetLongLearn(); }
void tearDown(void) {}

// ---- scoreLearnTable --------------------------------------------------------

void test_score_linear_table_is_smooth_full_score(void)
{
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
    t[i] = (uint8_t)i;
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(100, s.reach);
  TEST_ASSERT_EQUAL_UINT8(1, s.engageCF);
  TEST_ASSERT_EQUAL_UINT8(1, s.engageJump);
  TEST_ASSERT_EQUAL_UINT8(1, s.maxStep);
  TEST_ASSERT_TRUE(s.smooth);
  TEST_ASSERT_EQUAL_UINT8(100, s.score);
}

void test_score_never_engaged_scores_zero(void)
{
  uint8_t t[101];
  memset(t, 0, sizeof(t));
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(0, s.reach);
  TEST_ASSERT_EQUAL_UINT8(101, s.engageCF);
  TEST_ASSERT_EQUAL_UINT8(0, s.engageJump);
  TEST_ASSERT_EQUAL_UINT8(0, s.maxStep);
  TEST_ASSERT_FALSE(s.smooth);
  TEST_ASSERT_EQUAL_UINT8(0, s.score);
}

void test_score_first_engage_jump_is_allowed(void)
{
  // 0 up to CF 29, then 30 at CF 30 and +1 per step: the first jump is not a step.
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
    t[i] = (uint8_t)(i < 30 ? 0 : i);
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(30, s.engageCF);
  TEST_ASSERT_EQUAL_UINT8(30, s.engageJump);
  TEST_ASSERT_EQUAL_UINT8(1, s.maxStep);
  TEST_ASSERT_TRUE(s.smooth);
  TEST_ASSERT_EQUAL_UINT8(95, s.score); // 100 - (30 - 20) / 2
}

void test_score_big_step_after_engage_is_not_smooth(void)
{
  // Climbs 1 per CF to 49, then jumps to 70 at CF 50 (step 21 > LL_STEP_MAX).
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
  {
    int v = (i < 50) ? i : i + 20;
    t[i] = (uint8_t)(v > 100 ? 100 : v);
  }
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(21, s.maxStep);
  TEST_ASSERT_FALSE(s.smooth);
  TEST_ASSERT_EQUAL_UINT8(28, s.score); // 100 - 4 x (21 - 3)
}

void test_score_step_at_limit_is_smooth(void)
{
  // A single step of exactly LL_STEP_MAX still passes.
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
    t[i] = (uint8_t)(i <= 92 ? i : 100);
  // CF 92 -> 92, CF 93 -> 100: step 8
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(LL_STEP_MAX, s.maxStep);
  TEST_ASSERT_TRUE(s.smooth);
}

void test_score_reach_below_full_lock_is_not_smooth(void)
{
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
    t[i] = (uint8_t)(i * (LL_REACH_MIN - 1) / 100);
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(LL_REACH_MIN - 1, s.reach);
  TEST_ASSERT_FALSE(s.smooth);

  t[100] = LL_REACH_MIN; // reach exactly the minimum
  scoreLearnTable(t, s);
  TEST_ASSERT_TRUE(s.smooth);
}

void test_score_late_engage_is_not_smooth(void)
{
  uint8_t t[101];
  for (int i = 0; i <= 100; i++)
    t[i] = (uint8_t)(i <= LL_ENGAGE_MAX_CF ? 0 : 100);
  // engage first at LL_ENGAGE_MAX_CF + 1 with 100 % straight away
  LearnScore s;
  scoreLearnTable(t, s);
  TEST_ASSERT_EQUAL_UINT8(LL_ENGAGE_MAX_CF + 1, s.engageCF);
  TEST_ASSERT_FALSE(s.smooth);
}

// ---- longLearnStopIfMoving (Edge: learnMaxSpeed, no chassis-CAN condition) --

void test_stop_if_moving_stops_above_5_kmh(void)
{
  longLearnActive = true;
  hasCANChassis = true;
  receivedVehicleSpeed = 6;
  longLearnStopIfMoving();
  TEST_ASSERT_TRUE(longLearnMoved);
  TEST_ASSERT_TRUE(longLearnCancel);
  TEST_ASSERT_TRUE(haldexLearnCancel);
}

void test_stop_if_moving_keeps_running_at_5_kmh(void)
{
  longLearnActive = true;
  hasCANChassis = true;
  receivedVehicleSpeed = 5;
  longLearnStopIfMoving();
  TEST_ASSERT_FALSE(longLearnMoved);
  TEST_ASSERT_FALSE(longLearnCancel);
  TEST_ASSERT_FALSE(haldexLearnCancel);
}

void test_stop_if_moving_stale_speed_without_chassis_can_still_stops(void)
{
  // Edge layer: a speed left over from a bus that went quiet still stops the run.
  longLearnActive = true;
  hasCANChassis = false;
  receivedVehicleSpeed = 40;
  longLearnStopIfMoving();
  TEST_ASSERT_TRUE(longLearnMoved);
  TEST_ASSERT_TRUE(longLearnCancel);
}

void test_stop_if_moving_does_nothing_when_not_running(void)
{
  longLearnActive = false;
  receivedVehicleSpeed = 100;
  longLearnStopIfMoving();
  TEST_ASSERT_FALSE(longLearnMoved);
  TEST_ASSERT_FALSE(longLearnCancel);
}

// ---- startLongLearn refusals -------------------------------------------------

void test_start_long_learn_refused_when_moving_with_chassis_can(void)
{
  const char *why = nullptr;
  hasCANChassis = true;
  receivedVehicleSpeed = 1; // upstream: any speed with chassis CAN
  TEST_ASSERT_FALSE(startLongLearn(false, &why));
  TEST_ASSERT_NOT_NULL(why);
  TEST_ASSERT_FALSE(longLearnActive);
}

void test_start_long_learn_refused_on_stale_speed_without_chassis_can(void)
{
  // Edge interlock: above learnMaxSpeed refused even with the chassis bus quiet.
  const char *why = nullptr;
  hasCANChassis = false;
  receivedVehicleSpeed = learnMaxSpeed + 1;
  TEST_ASSERT_FALSE(startLongLearn(false, &why));
  TEST_ASSERT_NOT_NULL(why);
  TEST_ASSERT_FALSE(longLearnActive);
}

void test_start_long_learn_refused_while_a_learn_runs(void)
{
  const char *why = nullptr;
  haldexLearnActive = true;
  TEST_ASSERT_FALSE(startLongLearn(false, &why));
  TEST_ASSERT_NOT_NULL(why);
}

void test_start_long_learn_refused_without_frame_edit_blocks(void)
{
  const char *why = nullptr;
  haldexGeneration = 41; // Gen4.1 has no frame-edit blocks
  TEST_ASSERT_FALSE(startLongLearn(false, &why));
  TEST_ASSERT_NOT_NULL(why);
}

void test_start_long_learn_starts_when_parked(void)
{
  const char *why = nullptr;
  hasCANChassis = true;
  receivedVehicleSpeed = 0;
  TEST_ASSERT_TRUE(startLongLearn(false, &why));
  TEST_ASSERT_TRUE(longLearnActive);
  TEST_ASSERT_EQUAL_UINT8(LL_SWEEP, longLearnPhase);
  TEST_ASSERT_FALSE(longLearnMoved);
  longLearnActive = false;
}

// ---- bpkEffectiveCeilingNm ---------------------------------------------------

void test_bpk_ceiling_unchanged_when_danger_off(void)
{
  TEST_ASSERT_EQUAL_UINT16(220, bpkEffectiveCeilingNm(220, false, 320));
}

void test_bpk_ceiling_raised_by_danger_zone_only_if_higher(void)
{
  TEST_ASSERT_EQUAL_UINT16(320, bpkEffectiveCeilingNm(220, true, 320));
  TEST_ASSERT_EQUAL_UINT16_MESSAGE(400, bpkEffectiveCeilingNm(400, true, 320), "user value already higher");
}

void test_bpk_ceiling_never_exceeds_signal_max(void)
{
  TEST_ASSERT_EQUAL_UINT16(509, bpkEffectiveCeilingNm(600, false, 320));
  TEST_ASSERT_EQUAL_UINT16(509, bpkEffectiveCeilingNm(220, true, 700));
}

int main(int, char **)
{
  UNITY_BEGIN();
  RUN_TEST(test_score_linear_table_is_smooth_full_score);
  RUN_TEST(test_score_never_engaged_scores_zero);
  RUN_TEST(test_score_first_engage_jump_is_allowed);
  RUN_TEST(test_score_big_step_after_engage_is_not_smooth);
  RUN_TEST(test_score_step_at_limit_is_smooth);
  RUN_TEST(test_score_reach_below_full_lock_is_not_smooth);
  RUN_TEST(test_score_late_engage_is_not_smooth);
  RUN_TEST(test_stop_if_moving_stops_above_5_kmh);
  RUN_TEST(test_stop_if_moving_keeps_running_at_5_kmh);
  RUN_TEST(test_stop_if_moving_stale_speed_without_chassis_can_still_stops);
  RUN_TEST(test_stop_if_moving_does_nothing_when_not_running);
  RUN_TEST(test_start_long_learn_refused_when_moving_with_chassis_can);
  RUN_TEST(test_start_long_learn_refused_on_stale_speed_without_chassis_can);
  RUN_TEST(test_start_long_learn_refused_while_a_learn_runs);
  RUN_TEST(test_start_long_learn_refused_without_frame_edit_blocks);
  RUN_TEST(test_start_long_learn_starts_when_parked);
  RUN_TEST(test_bpk_ceiling_unchanged_when_danger_off);
  RUN_TEST(test_bpk_ceiling_raised_by_danger_zone_only_if_higher);
  RUN_TEST(test_bpk_ceiling_never_exceeds_signal_max);
  return UNITY_END();
}
