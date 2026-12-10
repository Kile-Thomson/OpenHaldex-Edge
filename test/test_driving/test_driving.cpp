// Characterization tests for the received-engagement scaling helper.
//
// These pin the CURRENT behaviour of:
//   * scaleHaldexEngagement(raw, inMin, inMax)  (src/OpenHaldexC6_Calculations.cpp)
//
// scaleHaldexEngagement replaces the raw Arduino map(raw, inMin, inMax, 0, 100)
// that parseCAN_hdx() (src/OpenHaldexC6_can.cpp) used to feed the uint8_t global
// receivedHaldexEngagement. map() extrapolates linearly outside the window, so
// an out-of-window raw byte produced a negative or >100 value that wrapped/
// overflowed when stored in uint8_t (e.g. -1 -> 255) and then drove the STOCK
// lockTarget and the broadcast frame. The new helper clamps first, so the
// result is always 0..100. For valid in-window frames it returns EXACTLY what
// map() returned before (no wire change) - the golden values below are derived
// independently from map()'s formula: (raw - inMin) * 100 / (inMax - inMin).
//
// Golden math for the gen1 window (inMin=128, inMax=198, span=70):
//   raw=128 -> (0)  * 100 / 70 = 0
//   raw=163 -> (35) * 100 / 70 = 50
//   raw=198 -> (70) * 100 / 70 = 100
// Out-of-window inputs (raw<128 or raw>198) clamp to 0 / 100 respectively.
//
// The helper is pure integer arithmetic and references no Arduino/TWAI symbols,
// so it is host-executable. A red assertion here means the scaling logic drifted;
// do NOT "fix" a golden to make a refactor pass.

#include <unity.h>
#include <cstdint>

#include <OpenHaldexC6_Calculations.h>

// Real functions under test (src/OpenHaldexC6_Calculations.cpp).
extern uint8_t scaleHaldexEngagement(uint8_t raw, uint8_t inMin, uint8_t inMax);
extern uint8_t lookupLearnCorrectionFactor(const uint8_t* table, uint8_t target);
extern uint8_t getLockTargetAdjustedValue(uint8_t value, bool invert);

void setUp(void) {}
void tearDown(void) {}

// ===========================================================================
// scaleHaldexEngagement(raw, inMin, inMax) - gen1 window 128..198
// ===========================================================================

void test_below_min_clamps_to_zero(void)
{
  // Negative/under-window: a raw byte below inMin must clamp to 0%, NOT
  // extrapolate to a negative value that wraps to a large uint8_t.
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, scaleHaldexEngagement(100, 128, 198),
                                  "raw below inMin -> 0 (clamped, no underflow)");
}

void test_at_min_is_zero(void)
{
  // Boundary: raw == inMin -> 0% (matches map()).
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, scaleHaldexEngagement(128, 128, 198),
                                  "raw at inMin -> 0");
}

void test_midpoint_matches_map(void)
{
  // In-window: raw=163 -> (163-128)*100/70 = 50, byte-identical to old map().
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(50u, scaleHaldexEngagement(163, 128, 198),
                                  "raw midpoint -> 50 (matches map())");
}

void test_at_max_is_hundred(void)
{
  // Boundary: raw == inMax -> 100% (matches map()).
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(100u, scaleHaldexEngagement(198, 128, 198),
                                  "raw at inMax -> 100");
}

void test_above_max_clamps_to_hundred(void)
{
  // Over-window: a raw byte above inMax must clamp to 100%, NOT extrapolate
  // past 100 (which would overflow/exceed the percentage contract).
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(100u, scaleHaldexEngagement(255, 128, 198),
                                  "raw above inMax -> 100 (clamped, no overflow)");
}

void test_zero_raw_with_high_min_is_zero_not_wrap(void)
{
  // The exact overflow the helper fixes: raw=0 with a 128 inMin. map() would
  // yield (0-128)*100/70 = -182 -> wraps to a large uint8_t. Clamp -> 0.
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, scaleHaldexEngagement(0, 128, 198),
                                  "raw=0 with inMin=128 -> 0, not a wrap");
}

void test_result_never_exceeds_hundred(void)
{
  // Invariant: across the entire uint8_t input domain the result is <= 100,
  // for every production window used in parseCAN_hdx().
  for (int raw = 0; raw <= 255; raw++)
  {
    TEST_ASSERT_TRUE_MESSAGE(scaleHaldexEngagement((uint8_t)raw, 128, 198) <= 100,
                             "gen1 window result must stay <= 100");
    TEST_ASSERT_TRUE_MESSAGE(scaleHaldexEngagement((uint8_t)raw, 128, 255) <= 100,
                             "gen2/gen4 window result must stay <= 100");
    TEST_ASSERT_TRUE_MESSAGE(scaleHaldexEngagement((uint8_t)raw, 0, 250) <= 100,
                             "gen5 window result must stay <= 100");
  }
}

void test_degenerate_window_returns_zero(void)
{
  // Defensive: inMax <= inMin has no valid span; helper must return 0 rather
  // than divide by zero or by a negative span.
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, scaleHaldexEngagement(200, 198, 198),
                                  "inMax == inMin -> 0 (degenerate window)");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, scaleHaldexEngagement(200, 198, 128),
                                  "inMax < inMin -> 0 (degenerate window)");
}

// ===========================================================================
// lookupLearnCorrectionFactor(table, target) - clamp to the CF of the
// highest learned engagement (argmax).
//
// Returns the smallest index i in 0..100 with table[i] >= target. When NO entry
// meets target (more lock requested than was ever learned), returns the index of
// the maximum learned engagement - the CF that produced the most lock the sweep
// actually measured. NOT 100: a hardcoded 100 makes the caller command the full
// frame value (full bpkCeilingNm) for a target the car never learned, the
// stuck-at-100% field symptom. argmax never extrapolates past learned data, and
// still beats the old inline loop's silent fall-through to 0.
// ===========================================================================

void test_lookup_reaches_target_returns_smallest_index(void)
{
  // table[i] = min(2*i, 100). Smallest i with table[i] >= 40 is i=20. This is
  // the SAME found-case behaviour as the old inline loop.
  uint8_t table[101];
  for (int i = 0; i <= 100; i++)
  {
    int v = 2 * i;
    table[i] = (uint8_t)(v > 100 ? 100 : v);
  }
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(20u, lookupLearnCorrectionFactor(table, 40),
                                  "smallest i with table[i]>=40 is 20");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(0u, lookupLearnCorrectionFactor(table, 0),
                                  "target 0 met at i=0");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(50u, lookupLearnCorrectionFactor(table, 100),
                                  "smallest i reaching the learned max (100) is 50");
}

void test_lookup_over_request_clamps_to_argmax_not_hundred(void)
{
  // Partial learn: engagement rises 0..30 across CF 0..30, then the rest of the
  // sweep never ran (0). Max learned engagement is 30 at CF 30. A target of 40
  // meets no entry, so the lookup clamps to CF 30 (argmax) - the most lock the
  // sweep proved reachable - NOT 100 (which would command the full frame for a
  // target the car never learned: the stuck-at-100% bug).
  uint8_t table[101] = {0};
  for (int i = 0; i <= 30; i++)
  {
    table[i] = (uint8_t)i; // learned region tops out at engagement 30 at CF 30
  }
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(30u, lookupLearnCorrectionFactor(table, 40),
                                  "no entry >= 40 -> clamp to argmax CF 30, not 100");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(30u, lookupLearnCorrectionFactor(table, 255),
                                  "no entry >= 255 -> clamp to argmax CF 30");
}

void test_adjval_over_request_clamps_to_argmax_not_full_lock(void)
{
  // End-to-end through getLockTargetAdjustedValue: with a valid but
  // partially-learned table whose max engagement (30 at CF 30) is below
  // lockTarget (40), the over-request delivers the corrected value at the argmax
  // CF (0xFE * 30 / 100 = 76), NOT the full frame (0xFE) and NOT zero. This is
  // the fix for the stuck-at-100% over-claim.
  state.mode             = MODE_6040; // not EXPERT
  state.pedalThreshold  = 0;         // throttle gate open -> lockEnabled() true
  disengageUnderSpeed    = 0;         // speed gate open
  disengageAboveSpeed    = 0;
  receivedPedalValue   = 0.0f;
  receivedVehicleSpeed = 0;
  haldexLearnActive      = false;
  haldexLearnTableValid  = true;
  lockTarget            = 40.0f; // not 0, not 100 -> learn-table branch
  for (int i = 0; i <= 100; i++)
  {
    haldexLearnTable[i] = (i <= 30) ? (uint8_t)i : 0; // learned tops out at CF 30
  }
  // cf clamps to argmax (30) -> corrected = 0xFE * 30 / 100 = 76.
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(76u, getLockTargetAdjustedValue(0xFE, false),
                                  "over-request clamps to argmax value, not full lock");
  TEST_ASSERT_NOT_EQUAL_MESSAGE(0xFE, getLockTargetAdjustedValue(0xFE, false),
                                "over-request must not command the full frame");
  TEST_ASSERT_NOT_EQUAL_MESSAGE(0x00, getLockTargetAdjustedValue(0xFE, false),
                                "over-request must not deliver zero lock");
}

// ===========================================================================

int main(int, char **)
{
  UNITY_BEGIN();

  RUN_TEST(test_below_min_clamps_to_zero);
  RUN_TEST(test_at_min_is_zero);
  RUN_TEST(test_midpoint_matches_map);
  RUN_TEST(test_at_max_is_hundred);
  RUN_TEST(test_above_max_clamps_to_hundred);
  RUN_TEST(test_zero_raw_with_high_min_is_zero_not_wrap);
  RUN_TEST(test_result_never_exceeds_hundred);
  RUN_TEST(test_degenerate_window_returns_zero);

  // learn-table lookup clamp
  RUN_TEST(test_lookup_reaches_target_returns_smallest_index);
  RUN_TEST(test_lookup_over_request_clamps_to_argmax_not_hundred);
  RUN_TEST(test_adjval_over_request_clamps_to_argmax_not_full_lock);

  return UNITY_END();
}
