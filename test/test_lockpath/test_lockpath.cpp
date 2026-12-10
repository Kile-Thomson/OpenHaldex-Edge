// Tests for the V11 lock path (src/OpenHaldexC6_Calculations.cpp): the lock
// request percent and its gates, the per-generation request bytes, Expert PT
// cells, the steering throttle override, the learn-table lookup on a table
// that levels off below 100 %, and the lock ramps inside updateLockTarget().
//
// The request bytes are what the Haldex receives. Expected values come from
// the byte ranges in the upstream changelog (V11.00.0, V11.00.13, V11.00.15)
// and the formulas next to each function.

#include <unity.h>
#include <cstdint>
#include <cstring>

#include <OpenHaldexC6_Calculations.h>

static const uint16_t SPEED_DEFAULT[speedArrayCount] = {0, 30, 60, 90, 120, 160, 180};
static uint8_t lockDefault[throttleArrayCount][speedArrayCount];
static bool lockDefaultSaved = false;

static void resetGlobals(void)
{
  if (!lockDefaultSaved)
  {
    memcpy(lockDefault, lockArray, sizeof(lockDefault));
    lockDefaultSaved = true;
  }
  memcpy(lockArray, lockDefault, sizeof(lockDefault));
  memcpy(speedArray, SPEED_DEFAULT, sizeof(SPEED_DEFAULT));

  // Every test runs at least 10 s after the one before, so the Expert PT
  // 250 ms hold from an earlier test never carries over.
  stubMillisNow += 10000;

  state.mode = MODE_FWD;
  state.pedalThreshold = 0;
  state.modeOverride = false;
  extBtnForceMode = false;
  tcForceMode = false;
  hazardForceMode = false;
  extButtonForceModeFlag = false;
  tcForceModeFlag = false;
  hazardForceModeFlag = false;
  forceModesPriority = 0;
  driveModeForce = false;
  lastDriveProfileMs = 0;

  disengageUnderSpeed = 0;
  disengageAboveSpeed = 0;
  receivedPedalValue = 0.0f;
  receivedVehicleSpeed = 0;

  followBrake = false;
  followHandbrake = false;
  followABS = true;
  brakeActive = false;
  handbrakeActive = false;
  brakeFromCAN = false;
  handbrakeFromCAN = false;
  absBrakingFromCAN = false;
  hasCANChassis = false;

  haldexGeneration = 1;
  gen2UnitType = 0;
  receivedHaldexTempC = -128;
  lockTarget = 0.0f;
  haldexLearnActive = false;
  haldexLearnCF = 0;
  haldexLearnTableValid = false;
  memset(haldexLearnTable, 0, 101);

  lockPTMask = 0;
  steeringScaleEnabled = true;
  steeringThrottleOverrideEnabled = false;
  steeringThrottleOverrideStart = 40;
  steeringThrottleOverrideFull = 75;
  receivedSteeringMs = 0;
  receivedSteeringAngle = 0.0f;
}

void setUp(void) { resetGlobals(); }
void tearDown(void) {}

// Ask for p % the way Learn does: lockRequestPercent() returns the learn CF as
// it is, so values above 100 reach the byte functions too.
static void requestPercent(uint8_t p)
{
  haldexLearnActive = true;
  haldexLearnCF = p;
}

// ===========================================================================
// lockRequestPercent and the lock gates
// ===========================================================================

void test_request_zero_when_nothing_asked(void)
{
  lockTarget = 0.0f;
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
}

void test_request_follows_lock_target_without_table(void)
{
  lockTarget = 50.0f;
  TEST_ASSERT_EQUAL_UINT8(50, lockRequestPercent());
  lockTarget = 1.0f;
  TEST_ASSERT_EQUAL_UINT8(1, lockRequestPercent());
  lockTarget = 99.0f;
  TEST_ASSERT_EQUAL_UINT8(99, lockRequestPercent());
  lockTarget = 100.0f;
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_request_above_100_is_capped(void)
{
  lockTarget = 150.0f;
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_request_learn_cf_wins_and_ignores_gates(void)
{
  // Learn sweeps the request itself; the gates do not apply to it.
  followHandbrake = true;
  handbrakeActive = true;
  lockTarget = 0.0f;
  requestPercent(37);
  TEST_ASSERT_EQUAL_UINT8(37, lockRequestPercent());
}

void test_gate_throttle(void)
{
  lockTarget = 100.0f;
  state.pedalThreshold = 50;
  receivedPedalValue = 10.0f;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_THROTTLE, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
  receivedPedalValue = 50.0f;
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_gate_under_speed(void)
{
  lockTarget = 100.0f;
  disengageUnderSpeed = 20;
  receivedVehicleSpeed = 19;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_UNDER_SPEED, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
  receivedVehicleSpeed = 20;
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_gate_above_speed(void)
{
  lockTarget = 100.0f;
  disengageAboveSpeed = 100;
  receivedVehicleSpeed = 101;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_ABOVE_SPEED, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
  receivedVehicleSpeed = 100;
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
}

void test_gate_handbrake_wire_and_can(void)
{
  lockTarget = 100.0f;
  followHandbrake = true;
  handbrakeActive = true; // input wire
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());

  handbrakeActive = false;
  handbrakeFromCAN = true; // car CAN, only counts with chassis CAN
  hasCANChassis = false;
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
  hasCANChassis = true;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
}

void test_gate_handbrake_off_when_follow_off(void)
{
  lockTarget = 100.0f;
  followHandbrake = false;
  handbrakeActive = true;
  hasCANChassis = true;
  handbrakeFromCAN = true;
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_gate_abs(void)
{
  lockTarget = 100.0f;
  followABS = true;
  absBrakingFromCAN = true;
  hasCANChassis = true;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_ABS, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());

  hasCANChassis = false; // stale ABS flag without the car's bus does not count
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());

  hasCANChassis = true;
  followABS = false; // off: our lock overrules the ABS
  TEST_ASSERT_EQUAL_HEX8(0, lockGateBlocking());
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
}

void test_gate_bits_combine(void)
{
  state.pedalThreshold = 50;
  receivedPedalValue = 0.0f;
  disengageUnderSpeed = 20;
  receivedVehicleSpeed = 5;
  followHandbrake = true;
  handbrakeActive = true;
  hasCANChassis = true;
  absBrakingFromCAN = true;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_THROTTLE | LOCK_GATE_UNDER_SPEED | LOCK_GATE_HANDBRAKE | LOCK_GATE_ABS,
                         lockGateBlocking());
}

void test_gates_close_every_lock_mode(void)
{
  // A closed gate gives 0 % in every lock mode, forced 50:50 included.
  followHandbrake = true;
  handbrakeActive = true;
  receivedPedalValue = 90.0f;
  const openHaldexMode_t modes[] = {MODE_5050, MODE_6040, MODE_7525, MODE_EXPERT};
  for (openHaldexMode_t m : modes)
  {
    state.mode = m;
    TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
  }
  state.mode = MODE_FWD;
  hazardForceMode = true;
  hazardForceModeFlag = true;
  hazardForceModeValue = 2;
  TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
}

void test_stock_and_fwd_ask_for_nothing_whatever_the_gates(void)
{
  // Stock and FWD never ask for lock, open gate or closed, so a gate can never
  // be the reason they send 0. (Whether the dashboard names a gate for them is
  // decided in API.cpp, not reachable here.)
  const openHaldexMode_t modes[] = {MODE_STOCK, MODE_FWD};
  for (openHaldexMode_t m : modes)
  {
    state.mode = m;
    followHandbrake = false;
    handbrakeActive = false;
    TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
    followHandbrake = true;
    handbrakeActive = true;
    TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
  }
  lockTarget = 0.0f;
  TEST_ASSERT_EQUAL_UINT8(0, lockRequestPercent());
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen1LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen2LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(0x7F, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  TEST_ASSERT_EQUAL_UINT8(0, gen5Esp14LockRequestByte());
}

// The dashboard's gate reason (API.cpp status): 0 for Stock, FWD or an Expert
// PT area whatever the gates, otherwise exactly lockGateBlocking().
void test_lock_gate_report(void)
{
  followHandbrake = true;
  handbrakeActive = true;
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateBlocking());

  TEST_ASSERT_EQUAL_HEX8(0, lockGateReport(MODE_STOCK, false));
  TEST_ASSERT_EQUAL_HEX8(0, lockGateReport(MODE_FWD, false));
  TEST_ASSERT_EQUAL_HEX8(0, lockGateReport(MODE_EXPERT, true)); // PT area = Stock
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateReport(MODE_5050, false));
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateReport(MODE_6040, false));
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateReport(MODE_7525, false));
  TEST_ASSERT_EQUAL_HEX8(LOCK_GATE_HANDBRAKE, lockGateReport(MODE_EXPERT, false));

  handbrakeActive = false; // gate open: nothing to report in any mode
  TEST_ASSERT_EQUAL_HEX8(0, lockGateReport(MODE_5050, false));
  TEST_ASSERT_EQUAL_HEX8(0, lockGateReport(MODE_EXPERT, false));
}

void test_closed_gate_sends_open_bytes(void)
{
  lockTarget = 100.0f;
  hasCANChassis = true;
  absBrakingFromCAN = true; // Follow ABS on by default
  TEST_ASSERT_EQUAL_HEX8(0x7F, vagLockRequestByte(GEN4_REQUEST_FULL, GEN4_REQUEST_FULL_BYTE));
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen1LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen2LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen4LockRequestByte());
  TEST_ASSERT_EQUAL_UINT8(0, gen5Esp14LockRequestByte());
}

// ===========================================================================
// Request bytes per generation
// ===========================================================================

// V11.00.0: Bremse_4 byte 0 = 0x7F at 0 %, 0x81..0xFC for 1-99 %, the unit's
// full byte at 100 % (0xFE Gen4, 0xFD 0AY where 0xFE means HOLD).
void test_vag_request_byte_0ay(void)
{
  requestPercent(0);
  TEST_ASSERT_EQUAL_HEX8(0x7F, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(1);
  TEST_ASSERT_EQUAL_HEX8(0x81, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(50);
  TEST_ASSERT_EQUAL_HEX8(0xBF, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xFC, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFD, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(150);
  TEST_ASSERT_EQUAL_HEX8(0xFD, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
  requestPercent(255);
  TEST_ASSERT_EQUAL_HEX8(0xFD, vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE));
}

void test_vag_request_byte_full_byte_is_the_callers(void)
{
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFE, vagLockRequestByte(GEN4_REQUEST_FULL, GEN4_REQUEST_FULL_BYTE));
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xFC, vagLockRequestByte(GEN4_REQUEST_FULL, GEN4_REQUEST_FULL_BYTE));
}

void test_vag_request_byte_never_invalid(void)
{
  // Never 0x00-0x7E, 0x80 or 0xFF: the unit ignores those or opens.
  for (int p = 0; p <= 255; p++)
  {
    requestPercent((uint8_t)p);
    const uint8_t b = vagLockRequestByte(GEN51_REQUEST_FULL, GEN51_REQUEST_FULL_BYTE);
    TEST_ASSERT_TRUE(b >= 0x7F);
    TEST_ASSERT_TRUE(b != 0x80);
    TEST_ASSERT_TRUE(b <= 0xFD);
  }
}

// V11.00.0: Gen1 02D ceiling 0x7F open, 0x81..0xC9, 0xFD full (0xCA+ is
// already full on the 02D). 50 % = 0xA5.
void test_gen1_request_byte(void)
{
  requestPercent(0);
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen1LockRequestByte());
  requestPercent(1);
  TEST_ASSERT_EQUAL_HEX8(0x81, gen1LockRequestByte());
  requestPercent(50);
  TEST_ASSERT_EQUAL_HEX8(0xA5, gen1LockRequestByte());
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xC9, gen1LockRequestByte());
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen1LockRequestByte());
  requestPercent(200);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen1LockRequestByte());
}

void test_gen1_partial_never_reaches_full_region(void)
{
  for (int p = 1; p <= 99; p++)
  {
    requestPercent((uint8_t)p);
    const uint8_t b = gen1LockRequestByte();
    TEST_ASSERT_TRUE(b >= 0x81);
    TEST_ASSERT_TRUE(b <= 0xC9);
  }
}

// V11.00.13 / V11.00.15: Gen2 0x7F at 0 %, 0xFD at 100 %; 1-99 % on the 1K0
// scale (105 steps, unit not known yet) stays inside 0x81..0xE9, and on a 7H0
// (85 steps) below 0xD6 where its valve is already full.
void test_gen2_request_byte_1k0(void)
{
  gen2UnitType = 0;
  requestPercent(0);
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen2LockRequestByte());
  requestPercent(1);
  TEST_ASSERT_EQUAL_HEX8(0x81, gen2LockRequestByte());
  requestPercent(50);
  TEST_ASSERT_EQUAL_HEX8(0xB5, gen2LockRequestByte());
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xE8, gen2LockRequestByte());
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen2LockRequestByte());
  requestPercent(180);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen2LockRequestByte());
  gen2UnitType = 2; // 1K0 identified
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xE8, gen2LockRequestByte());
}

void test_gen2_request_byte_7h0(void)
{
  gen2UnitType = 1;
  requestPercent(1);
  TEST_ASSERT_EQUAL_HEX8(0x81, gen2LockRequestByte());
  requestPercent(50);
  TEST_ASSERT_EQUAL_HEX8(0xAB, gen2LockRequestByte());
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xD4, gen2LockRequestByte());
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen2LockRequestByte());
}

void test_gen2_partial_range(void)
{
  for (int u = 0; u <= 2; u++)
  {
    gen2UnitType = (uint8_t)u;
    for (int p = 1; p <= 99; p++)
    {
      requestPercent((uint8_t)p);
      const uint8_t b = gen2LockRequestByte();
      TEST_ASSERT_TRUE(b >= 0x81);
      TEST_ASSERT_TRUE(b <= ((u == 1) ? 0xD5 : 0xE9));
    }
  }
}

// V11.00.0: 0CQ ESP_14 Min = Max = 0..250 (0.4 % per step); never above 250
// (251 and up = no ESP request, 252 opens the clutch).
void test_gen5_esp14_request_byte(void)
{
  requestPercent(0);
  TEST_ASSERT_EQUAL_UINT8(0, gen5Esp14LockRequestByte());
  requestPercent(1);
  TEST_ASSERT_EQUAL_UINT8(3, gen5Esp14LockRequestByte());
  requestPercent(50);
  TEST_ASSERT_EQUAL_UINT8(125, gen5Esp14LockRequestByte());
  requestPercent(99);
  TEST_ASSERT_EQUAL_UINT8(248, gen5Esp14LockRequestByte());
  requestPercent(100);
  TEST_ASSERT_EQUAL_UINT8(250, gen5Esp14LockRequestByte());
  requestPercent(150);
  TEST_ASSERT_EQUAL_UINT8(250, gen5Esp14LockRequestByte());
  requestPercent(255);
  TEST_ASSERT_EQUAL_UINT8(250, gen5Esp14LockRequestByte());
}

void test_gen5_esp14_never_above_250(void)
{
  for (int p = 0; p <= 255; p++)
  {
    requestPercent((uint8_t)p);
    TEST_ASSERT_TRUE(gen5Esp14LockRequestByte() <= 250);
  }
}

// V11.00.15: Gen4 lock % = % of the present capacity from the oil temperature;
// 0xFD (14000) is the most a partial request can ask, 0xFE = whole capacity.
void test_gen4_request_byte_cold(void)
{
  receivedHaldexTempC = -128; // no temperature yet: cold capacity 32000
  TEST_ASSERT_EQUAL_UINT16(32000, gen4CapacityUnits());
  requestPercent(0);
  TEST_ASSERT_EQUAL_HEX8(0x7F, gen4LockRequestByte());
  requestPercent(1);
  TEST_ASSERT_EQUAL_HEX8(0x83, gen4LockRequestByte());
  requestPercent(43);
  TEST_ASSERT_EQUAL_HEX8(0xFB, gen4LockRequestByte());
  requestPercent(44); // cold: 44-99 % all send the top step
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen4LockRequestByte());
  requestPercent(99);
  TEST_ASSERT_EQUAL_HEX8(0xFD, gen4LockRequestByte());
  requestPercent(100);
  TEST_ASSERT_EQUAL_HEX8(0xFE, gen4LockRequestByte());
  requestPercent(200);
  TEST_ASSERT_EQUAL_HEX8(0xFE, gen4LockRequestByte());
}

void test_gen4_request_byte_hot(void)
{
  receivedHaldexTempC = 120; // capacity 22280
  TEST_ASSERT_EQUAL_UINT16(22280, gen4CapacityUnits());
  requestPercent(50);
  TEST_ASSERT_EQUAL_HEX8(0xE3, gen4LockRequestByte());
  receivedHaldexTempC = 90;
  TEST_ASSERT_EQUAL_UINT16(25822, gen4CapacityUnits());
}

// ===========================================================================
// Learn table that levels off below 100 %
// ===========================================================================

static void plateauTable(void)
{
  // Engagement climbs with CF up to 80 at CF 80, then stays at 80.
  haldexLearnTableValid = true;
  for (int i = 0; i <= 100; i++)
    haldexLearnTable[i] = (uint8_t)(i <= 80 ? i : 80);
}

void test_plateau_in_range_request_uses_table(void)
{
  plateauTable();
  lockTarget = 50.0f;
  TEST_ASSERT_EQUAL_UINT8(50, lockRequestPercent());
}

void test_plateau_full_request_sends_full_byte(void)
{
  // R1-01: full lock (100 %) skips the learn table, so 50:50 on a table that
  // tops out below 100 still sends each unit's full-lock byte, as upstream
  // does and as Edge did before V11.
  plateauTable();
  lockTarget = 100.0f;
  TEST_ASSERT_EQUAL_UINT8(100, lockRequestPercent());
  TEST_ASSERT_EQUAL_HEX8(GEN4_REQUEST_FULL_BYTE, vagLockRequestByte(GEN4_REQUEST_FULL, GEN4_REQUEST_FULL_BYTE)); // 0xFE
  TEST_ASSERT_EQUAL_UINT8(250, gen5Esp14LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(GEN1_REQUEST_FULL_BYTE, gen1LockRequestByte()); // 0xFD
}

void test_plateau_99_request_clamps_to_first_max(void)
{
  // Edge: a partial request above anything the table reached asks for the
  // FIRST CF with the highest learned engagement (80), not CF 100.
  plateauTable();
  lockTarget = 99.0f;
  TEST_ASSERT_EQUAL_UINT8(80, lockRequestPercent());
  TEST_ASSERT_EQUAL_HEX8(0xE4, vagLockRequestByte(GEN4_REQUEST_FULL, GEN4_REQUEST_FULL_BYTE)); // 0x80 + 100
  TEST_ASSERT_EQUAL_UINT8(200, gen5Esp14LockRequestByte());
  TEST_ASSERT_EQUAL_HEX8(0xBB, gen1LockRequestByte()); // 80 % ceiling: 0x80 + 59
}

void test_plateau_with_a_dip_uses_first_max(void)
{
  haldexLearnTableValid = true;
  for (int i = 0; i <= 100; i++)
    haldexLearnTable[i] = (uint8_t)(i <= 70 ? i + 10 : 75);
  haldexLearnTable[90] = 80; // second 80 later on
  lockTarget = 99.0f; // a partial request: 100 % skips the table
  TEST_ASSERT_EQUAL_UINT8(70, lockRequestPercent());
}

// ===========================================================================
// Expert PT cells (V11.00.12): on at >= 55 % PT share, off at <= 45 %, at
// least 250 ms in a state before it may change.
// ===========================================================================

// Live point on throttle node 45 and between speed nodes 0 and 100, so the PT
// share equals speed / 100 when cell (throttle 45, speed 100) is PT.
#define PT_CELL_BIT (3 * speedArrayCount + 1)

static void ptSetup(void)
{
  speedArray[1] = 100;
  speedArray[2] = 105;
  speedArray[3] = 110;
  state.mode = MODE_EXPERT;
  receivedPedalValue = 45.0f;
  lockPTMask = 1ULL << PT_CELL_BIT;
}

void test_pt_turns_on_at_55_percent(void)
{
  ptSetup();
  receivedVehicleSpeed = 54;
  TEST_ASSERT_FALSE(expertPtActive());
  receivedVehicleSpeed = 55;
  TEST_ASSERT_TRUE(expertPtActive());
}

void test_pt_turns_off_at_45_percent(void)
{
  ptSetup();
  receivedVehicleSpeed = 80;
  TEST_ASSERT_TRUE(expertPtActive());
  stubMillisNow += 1000;
  receivedVehicleSpeed = 46; // inside the band: stays on
  TEST_ASSERT_TRUE(expertPtActive());
  receivedVehicleSpeed = 45;
  TEST_ASSERT_FALSE(expertPtActive());
}

void test_pt_holds_250_ms_after_a_change(void)
{
  ptSetup();
  receivedVehicleSpeed = 80;
  TEST_ASSERT_TRUE(expertPtActive()); // on at T
  receivedVehicleSpeed = 0;           // share 0
  stubMillisNow += 100;
  TEST_ASSERT_TRUE(expertPtActive());
  stubMillisNow += 149; // T + 249
  TEST_ASSERT_TRUE(expertPtActive());
  stubMillisNow += 1; // T + 250
  TEST_ASSERT_FALSE(expertPtActive());
  receivedVehicleSpeed = 80; // back on needs another 250 ms
  stubMillisNow += 249;
  TEST_ASSERT_FALSE(expertPtActive());
  stubMillisNow += 1;
  TEST_ASSERT_TRUE(expertPtActive());
}

void test_pt_off_at_once_outside_expert(void)
{
  ptSetup();
  receivedVehicleSpeed = 80;
  TEST_ASSERT_TRUE(expertPtActive());
  state.mode = MODE_5050; // no dwell when Expert is not in use
  TEST_ASSERT_FALSE(expertPtActive());
}

void test_pt_area_is_stock_and_zero_lock(void)
{
  ptSetup();
  receivedVehicleSpeed = 80;
  TEST_ASSERT_TRUE(stockEffective());
  TEST_ASSERT_EQUAL_FLOAT(0.0f, getLockTargetAdjustment());
}

void test_pt_forced_expert_counts(void)
{
  ptSetup();
  state.mode = MODE_FWD;
  extBtnForceMode = true;
  extButtonForceModeFlag = true;
  extBtnForceModeValue = 5; // forced Expert
  receivedVehicleSpeed = 80;
  TEST_ASSERT_TRUE(stockEffective());
}

void test_pt_blend_uses_number_cells_only(void)
{
  // Below the PT threshold the lock comes from the number cells only: with
  // PT share 30 % the PT cell's own number (80) must not pull the lock up.
  ptSetup();
  lockArray[3][0] = 40;
  lockArray[3][1] = 80; // the PT cell
  receivedVehicleSpeed = 30;
  TEST_ASSERT_FALSE(expertPtActive());
  TEST_ASSERT_EQUAL_FLOAT(40.0f, getLockTargetAdjustment());
  lockPTMask = 0; // without PT the same point blends to 52
  TEST_ASSERT_EQUAL_FLOAT(52.0f, getLockTargetAdjustment());
}

// ===========================================================================
// Steering throttle override (V11.00.6)
// ===========================================================================

static void steeringSetup(void)
{
  haldexGeneration = 4; // a generation with the steering scale
  state.mode = MODE_5050;
  steeringScaleEnabled = true;
  receivedSteeringMs = (uint32_t)stubMillisNow;
  receivedSteeringAngle = 180.0f; // default curve: 50 % at 180 deg
  steeringThrottleOverrideEnabled = true;
  steeringThrottleOverrideStart = 40;
  steeringThrottleOverrideFull = 75;
}

// V11.00.6 worked example at 180 deg (curve 50 %), Start 40, Full 75:
// 40 % pedal -> 50 %, 57.5 % -> 75 %, 75 % and up -> 100 %.
void test_steering_override_worked_example(void)
{
  steeringSetup();
  receivedPedalValue = 40.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, getLockTargetAdjustment());
  TEST_ASSERT_EQUAL_UINT8(0, steeringThrottleOverridePct());
  receivedPedalValue = 57.5f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 75.0f, getLockTargetAdjustment());
  TEST_ASSERT_EQUAL_UINT8(50, steeringThrottleOverridePct());
  receivedPedalValue = 75.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, getLockTargetAdjustment());
  TEST_ASSERT_EQUAL_UINT8(100, steeringThrottleOverridePct());
  receivedPedalValue = 100.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, getLockTargetAdjustment());
}

void test_steering_override_off_keeps_curve(void)
{
  steeringSetup();
  steeringThrottleOverrideEnabled = false;
  receivedPedalValue = 100.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, getLockTargetAdjustment());
}

void test_steering_override_no_pedal_is_no_override(void)
{
  // Chassis CAN lost = pedal 0 = no override.
  steeringSetup();
  receivedPedalValue = 0.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, getLockTargetAdjustment());
}

void test_steering_override_scales_partial_modes(void)
{
  steeringSetup();
  state.mode = MODE_6040; // 40 % x 75 % at 57.5 % pedal
  receivedPedalValue = 57.5f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, getLockTargetAdjustment());
}

void test_steering_stale_means_no_reduction(void)
{
  steeringSetup();
  steeringThrottleOverrideEnabled = false;
  receivedSteeringMs = (uint32_t)(stubMillisNow - steeringStaleMs - 1);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, getLockTargetAdjustment());
}

// ===========================================================================
// Lock ramps inside updateLockTarget (Edge ms ramps; 0 ms = instant)
// ===========================================================================

void test_update_lock_target_ramps(void)
{
  lockReleaseEnabled = true;
  lockEngageRampMs = 0;   // instant engage
  lockReleaseRampMs = 500; // full release in 500 ms
  state.mode = MODE_FWD;
  updateLockTarget();
  stubMillisNow += 100;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, lockTarget);

  state.mode = MODE_5050;
  stubMillisNow += 100;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, lockTarget); // 0 ms = instant

  state.mode = MODE_FWD;
  stubMillisNow += 100;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.0f, lockTarget); // 100 ms of 500
  stubMillisNow += 400;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, lockTarget);

  lockReleaseRampMs = 0; // instant release
  state.mode = MODE_5050;
  stubMillisNow += 100;
  updateLockTarget();
  state.mode = MODE_FWD;
  stubMillisNow += 10;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, lockTarget);

  lockReleaseRampMs = 500; // restore the defaults
}

void test_update_lock_target_without_ramps_is_instant(void)
{
  lockReleaseEnabled = false;
  state.mode = MODE_5050;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, lockTarget);
  state.mode = MODE_FWD;
  stubMillisNow += 1;
  updateLockTarget();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, lockTarget);
  lockReleaseEnabled = true;
}

int main(int, char **)
{
  UNITY_BEGIN();

  RUN_TEST(test_request_zero_when_nothing_asked);
  RUN_TEST(test_request_follows_lock_target_without_table);
  RUN_TEST(test_request_above_100_is_capped);
  RUN_TEST(test_request_learn_cf_wins_and_ignores_gates);
  RUN_TEST(test_gate_throttle);
  RUN_TEST(test_gate_under_speed);
  RUN_TEST(test_gate_above_speed);
  RUN_TEST(test_gate_handbrake_wire_and_can);
  RUN_TEST(test_gate_handbrake_off_when_follow_off);
  RUN_TEST(test_gate_abs);
  RUN_TEST(test_gate_bits_combine);
  RUN_TEST(test_gates_close_every_lock_mode);
  RUN_TEST(test_stock_and_fwd_ask_for_nothing_whatever_the_gates);
  RUN_TEST(test_lock_gate_report);
  RUN_TEST(test_closed_gate_sends_open_bytes);

  RUN_TEST(test_vag_request_byte_0ay);
  RUN_TEST(test_vag_request_byte_full_byte_is_the_callers);
  RUN_TEST(test_vag_request_byte_never_invalid);
  RUN_TEST(test_gen1_request_byte);
  RUN_TEST(test_gen1_partial_never_reaches_full_region);
  RUN_TEST(test_gen2_request_byte_1k0);
  RUN_TEST(test_gen2_request_byte_7h0);
  RUN_TEST(test_gen2_partial_range);
  RUN_TEST(test_gen5_esp14_request_byte);
  RUN_TEST(test_gen5_esp14_never_above_250);
  RUN_TEST(test_gen4_request_byte_cold);
  RUN_TEST(test_gen4_request_byte_hot);

  RUN_TEST(test_plateau_in_range_request_uses_table);
  RUN_TEST(test_plateau_full_request_sends_full_byte);
  RUN_TEST(test_plateau_99_request_clamps_to_first_max);
  RUN_TEST(test_plateau_with_a_dip_uses_first_max);

  RUN_TEST(test_pt_turns_on_at_55_percent);
  RUN_TEST(test_pt_turns_off_at_45_percent);
  RUN_TEST(test_pt_holds_250_ms_after_a_change);
  RUN_TEST(test_pt_off_at_once_outside_expert);
  RUN_TEST(test_pt_area_is_stock_and_zero_lock);
  RUN_TEST(test_pt_forced_expert_counts);
  RUN_TEST(test_pt_blend_uses_number_cells_only);

  RUN_TEST(test_steering_override_worked_example);
  RUN_TEST(test_steering_override_off_keeps_curve);
  RUN_TEST(test_steering_override_no_pedal_is_no_override);
  RUN_TEST(test_steering_override_scales_partial_modes);
  RUN_TEST(test_steering_stale_means_no_reduction);

  RUN_TEST(test_update_lock_target_ramps);
  RUN_TEST(test_update_lock_target_without_ramps_is_instant);

  return UNITY_END();
}
