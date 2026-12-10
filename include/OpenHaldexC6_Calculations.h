#pragma once

#include <OpenHaldexC6_defs.h>

// Learn Haldex table
extern uint8_t haldexLearnTable[101];
extern bool haldexLearnTableValid;
// Pre-sweep snapshot, restored on learn cancel/abort (see globals.cpp).
extern uint8_t haldexLearnTableBackup[101];
extern bool haldexLearnTableBackupValid;
extern volatile bool haldexLearnActive;
extern volatile bool haldexLearnCancel;
extern volatile uint8_t haldexLearnStep;
extern volatile uint8_t haldexLearnCF;
void learnTableForget(); // V11.00.14 (2026-11-27): drop the learn table (generation changed - it was learned on another unit)

float getLockTargetAdjustment();

// Which of the speed / throttle settings is holding lock at 0% right now, as
// LOCK_GATE_* bits (see _defs.h); 0 = nothing is blocking.
uint8_t lockGateBlocking();
uint8_t lockGateReport(int modeInUse, bool expertPt); // status reason: 0 for Stock, FWD or a PT area, else lockGateBlocking()

// Which force-mode value applies right now: 0..5 (Stock/FWD/5050/6040/7525/
// Expert) when an enabled force trigger's flag is active (priority picked by
// forceModesPriority), or -1 when no force mode applies. Used by
// getLockTargetAdjustment and by the inline gateway to detect "effective
// mode is Stock", which must mean untouched passthrough - never frame edits
// built from mirrored engagement (the stuck-at-100% feedback loop).
int getForcedModeValue();

// The mode the car's drive mode select is forcing right now (0..5), or -1 when the
// feature is off, the drive profile hasn't been read in the last 3 s, or that
// profile is set to N/A. Lowest priority: TC / hazards / external button win.
int getDriveModeForcedValue();
static float getExpertLockTarget();
uint8_t getLockTargetAdjustedValue(uint8_t value, bool invert);

// Direct-lock request units (V11.00.0) - see OpenHaldexC6_Calculations.cpp
uint8_t lockRequestPercent();               // 0-100 % to ask for now (learn sweep, learn table, lock gates applied)
uint8_t vagLockRequestByte(uint8_t fullSteps, uint8_t fullLockByte); // Bremse_4 byte 0: 0x7F at 0 %, 0x81..0xFC, fullLockByte at 100 %
uint8_t gen4LockRequestByte();   // Gen4 0BR Bremse_4 byte 0: lock % of the present capacity (0x81..0xFD), 0xFE at 100 % (2026-11-27)
uint16_t gen4CapacityUnits();    // Gen4 0BR present capacity F1B00 from its oil temperature (0x2C0 b4), MODELLED

// Brake / handbrake / ABS for the Haldex (V11.00.0)
bool brakeForHaldex();      // Follow Brake on and the brake pedal is pressed (wire or CAN)
bool handbrakeForHaldex();  // Follow Handbrake on and the handbrake is pulled (wire or CAN)
bool absBrakingForHaldex(); // Follow ABS on and the ABS module is braking

// Gen1 02D lock request (V11.00.0) - see OpenHaldexC6_Calculations.cpp
uint8_t gen2LockRequestByte();                       // V11.00.13 Bremse_4 byte 0 ceiling: 0x7F at 0 %, 0x81..0xE9, 0xFD at 100 %
uint8_t gen1LockRequestByte();                      // Bremse_4 byte 0 ceiling: 0x7F at 0 %, 0x81..0xC9, 0xFD at 100 %
bool gen1CeilingRequestActive();                // true when Bremse_4 byte 0 is the lock request (standalone, or the car sends 0x2A0)
uint8_t gen1DemandValue(uint8_t fullValue);    // Motor_1 / Bremse_3 demand byte (max while the ceiling is the lock request)
uint8_t gen1LossTorqueByte(uint8_t oemValue); // Motor_1 byte 6 loss torque (subtracted by the unit)

// Gen2 7H0 / 1K0 (V11.00.0) - see OpenHaldexC6_Calculations.cpp
uint8_t gen2DemandValue(uint8_t fullValue);      // Motor_1 b1/b5, Bremse_3 slip byte: full while the Bremse_4 lock request is on the bus and lock is wanted

// ---- Our frames vs the car's (V11.00.7) -------------------------------------
// Every frame-edit generation, both modes: a block ON = the Haldex gets OUR
// whole frame for that ID (the standalone builders) and the car's copy is held
// back; OFF = the car's own frame goes through untouched. Car IDs that aren't
// in the block table go through in normal mode and are held back in
// standalone, except during Long Learn (unlistedPassMode) and the IDs Long
// Learn found cut the lock (heldBackIds - never passed).
bool stockEffective();    // effective mode is Stock (force triggers applied), or Expert sitting in a PT area
bool expertPtActive();   // V11.00.12: Expert is the mode in use and the live point is in a PT area of the map
bool ownFramesActive();  // our frames are going to the Haldex right now
const char *learnNotPossibleReason(); // nullptr = Learn can command lock now (any mode); else why not (OEM on a standalone-only generation)
// lockTarget from mode / triggers / gates, with the engage / release ramps.
// updateLockTarget takes stateMutex itself: never call it while holding the lock.
// It has no firmware caller; the native tests use it.
// updateLockTargetLocked is the same body for callers that already hold it,
// and is what the firmware calls (the standalone 100 ms bucket and the Gen4.1
// chassis path, both under their hold).
void updateLockTarget();
void updateLockTargetLocked();

// Slew one step of the lock-target rate limiter. Ramp times are milliseconds for
// a full 0<->100 travel: rising transitions take engageMs, falling transitions
// take releaseMs. 0 ms = instant in that direction (falling 0 is an instant
// release, where the old %/s scheme read rate 0 as "never releases").
// A ramp of N ms moves 100000 * dtS / N percent per step. Pure, host-testable.
float lockRateLimitStep(float current, float target, uint16_t engageMs, uint16_t releaseMs, float dtS);

// One-time migration of a persisted lock-ramp rate (%/s, the pre-ms unit) to the
// full-travel time in ms. rate <= 0 maps to 0 ms (instant); otherwise
// ms = round(100000 / rate), clamped to the 1000 ms slider ceiling. Pure.
uint16_t lockRampMsFromRate(float ratePerSec);

// %/s lock-release rate (web, BLE, backup files) <-> the ms-for-full-travel the
// ramp stores. Rate -> ms: 500 or more = 0 ms (instant, what 0 ms reads back
// as), under 100 = 1000 ms (the ceiling of the ms key and the NVS migration).
// ms -> rate: 0 ms reads as 500, otherwise clamped to 5..500. Pure.
uint16_t lockRampMsFromPctRate(uint16_t ratePerSec);
uint16_t lockPctRateFromRampMs(uint16_t rampMs);

#define CAR_BLOCK_SLOTS 32 // per-bit frame capture: every generation's blocks fit in bits 0-31
#define UNLISTED_MAX 64    // car IDs outside the block table we keep track of (more = one "overflow" group)
#define HELD_BACK_MAX 4    // car IDs Long Learn can keep away from the Haldex

struct CarFrameSeen
{
    uint32_t id;     // CAN ID
    uint32_t lastMs; // millis() when last seen (0 = never)
    uint8_t data[8];
    uint8_t dlc;
    bool extd;       // 29-bit ID
};
extern CarFrameSeen carBlockFrame[CAR_BLOCK_SLOTS]; // last car frame per block bit (active generation)
extern uint8_t ourBlockData[CAR_BLOCK_SLOTS][8];    // last frame WE sent per block bit
extern uint32_t ourBlockMs[CAR_BLOCK_SLOTS];        // millis() of that send (0 = never)
extern CarFrameSeen unlistedFrames[UNLISTED_MAX];   // car IDs outside the block table, in order first seen
extern volatile uint8_t unlistedCount;
extern volatile bool unlistedOverflow;              // more unlisted IDs than UNLISTED_MAX were seen

enum
{
    UNL_FOLLOW_MODE = 0, // normal mode: pass; standalone: hold back (the bench bus)
    UNL_HOLD_ALL,        // Long Learn "all ours": every unlisted car ID held back
    UNL_PASS_SET         // Long Learn: only unlistedPassSet (+ the overflow group if unlistedPassOverflow) go through
};
extern volatile uint8_t unlistedPassMode;
extern volatile uint64_t unlistedPassSet;  // bit i = unlistedFrames[i]
extern volatile bool unlistedPassOverflow;
extern uint32_t heldBackIds[HELD_BACK_MAX]; // ID | HELD_BACK_EXTD for 29-bit; 0 = empty slot. Saved.
#define HELD_BACK_EXTD 0x80000000UL

void noteOurFrame(const twai_message_t &f);     // standaloneTx(): remember what we sent per block
bool carFrameToHaldex(const twai_message_t &f); // can.cpp: should this car frame go to the Haldex?
void resetFrameCapture();                       // forget captured car / our frames and unlisted IDs

// Starts the manual Learn task. Refused (haldexLearnStep = 103) above
// learnMaxSpeed, and a no-op while any learn runs.
void startHaldexLearn();

// Blocking learn sweep (CF 0..100, 300 ms/step) - the body of the manual Learn
// task, shared with Long Learn. Must be called from a task. preHoldMs > 0 holds
// CF=0 first until the Haldex has released (or the hold times out) so residual
// engagement from a previous sweep does not lift the bottom of the table.
// Returns true when the sweep completed and recorded at least one non-zero
// engagement (i.e. haldexLearnTableValid was set).
bool runLearnSweep(uint32_t preHoldMs = 0);

// Gen5 (0CQ/VAQ) ESP_19 wheel-speed simulation, shared by standalone frame
// generation and normal-mode in-place editing (both call this so the two
// copies can't drift). Wheel speed MUST keep changing or the Haldex slowly
// disengages (found by trial and error on real hardware). A lockTarget-
// proportional front/rear delta was tried here and made things worse on the
// car (lock faded then collapsed to 0%), so this stays the flat, proven
// dither. Fills data[0..7] and advances the shared counters.
// V11.00.0: the speeds no longer scale with the lock (OEM code, spec_gen5_0cq
// D6) - they are always the values that used to be sent at 100 % lock.
void fillEsp19WheelSpeeds(uint8_t data[8]);

// Gen5 0CQ ESP_14 lock request (V11.00.0) - see OpenHaldexC6_Calculations.cpp.
// 0..250 for ESP_14 bytes 6 AND 7 (Min = Max = exact clutch target, 0.4 %/step).
uint8_t gen5Esp14LockRequestByte();

// Motor_11 (0x0A7) BPK packing, shared by standalone generation and normal-mode
// in-place editing so the two can't drift. Fills data[0..7] (byte 0 is left as
// a CRC placeholder for the caller) from the runtime BPK tunables in defs.h.
void fillMotor11Bpk(uint8_t data[8], uint8_t counter);

// Danger Zone is live this cycle: toggle on, full lock requested (> 99 %), not
// in a learn sweep. When true the Motor_11 packers use BPK packing with the
// ceiling raised to dangerZoneNm, whatever the Fix Hunting toggle says.
bool dangerZoneActive();

// Effective Motor_11 BPK ceiling: the user's calibration, raised to the Danger
// Zone value while it is live, never above the 509 Nm the 10-bit field holds.
uint16_t bpkEffectiveCeilingNm(uint16_t ceilingNm, bool dangerActive, uint16_t dangerNm);

// Stores what the Motor_11 BPK packer computed this cycle, for the serial lab
// task to stream out. Called from both BPK code paths at the Motor_11 rate.
void bpkLogSample(uint16_t torqueNm, uint16_t istNm, uint16_t solfNm);

// ---- Serial lab (USB diagnostic harness) ------------------------------------
// Line-based control + telemetry over USB serial so a host script can drive
// ceiling/floor/lock/packing values and watch the Haldex respond in real time,
// instead of rebuilding firmware per experiment. See OpenHaldexC6_SerialLab.cpp.
void setupSerialLab();

// ---- Long Learn (V11.00.7: our frames vs the car's) -------------------------
// Finds which frame the Haldex needs from US in this car. All ours (= the
// bench bus) must reach LL_REACH_MIN smoothly; then each block is swapped to
// the car's frame on its own - a drop below LL_REACH_MIN at full lock means
// KEEP OURS - and the car IDs we don't know are let through to find one we're
// missing. See longLearnTask() in tasks.cpp for the flow.
// Scores a learn table for "smoothness": the Haldex may jump on its first
// engage step (e.g. 0 -> 30 %) but after that must climb without steps larger
// than LL_STEP_MAX and reach LL_REACH_MIN by CF 100.
struct LearnScore
{
    uint8_t reach;      // engagement at CF 100
    uint8_t maxStep;    // largest single-step rise AFTER the first engage step
    uint8_t engageCF;   // first CF with non-zero engagement (101 = never)
    uint8_t engageJump; // engagement recorded at engageCF
    uint8_t score;      // 0-100 composite used to rank configurations
    bool smooth;        // passes all three smoothness criteria
};
#define LL_REACH_MIN 90     // % engagement at CF 100 that counts as "full lock" (all ours must reach it; a swap below it = keep ours)
#define LL_STEP_MAX 8       // largest tolerated single-step rise after engage
#define LL_ENGAGE_MAX_CF 60 // must have started engaging by this CF
#define LL_BPK_STEP_NM 40   // 0CQ retry: torque-ceiling walk step (units differ in the ceiling they need)
#define LL_BPK_MAX_NM 500   // 0CQ retry: highest ceiling the walk tries
#define LL_MOVING_KMH 5     // Long Learn stops (and restores) above this road speed
// CF points each swap is read at. Only the 100 % point decides; the others are
// logged so a part-lock change can still be seen in the report.
#define LL_NPTS 4
static const uint8_t LL_POINT_CF[LL_NPTS] = {20, 40, 70, 100};
void scoreLearnTable(const uint8_t *table, LearnScore &out);

// Phase numbers are also sent over ESP-NOW (ohx status longPhase) - append only.
enum
{
    LL_IDLE = 0,
    LL_SWEEP,     // "All ours": every block ours, every car ID held back, full sweep
    LL_BPK,       // "Retry": all ours not smooth / short - again; 0CQ: Fix Hunting on, then the torque-ceiling walk
    LL_BLOCKS,    // "Car's frames": each block swapped to the car's on its own
    LL_FINAL,     // confirmation sweep on the final set
    LL_DONE,
    LL_CANCELLED,
    LL_FAILED,    // see longLearnFailReason - previous state restored
    LL_UNLISTED   // "Unknown car IDs": the car IDs we don't have a block for
};
enum
{
    LLF_NONE = 0,
    LLF_NO_DATA,    // all ours got no Haldex feedback at all
    LLF_NOT_SMOOTH, // all ours did not give a smooth LL_REACH_MIN (after the retry)
    LLF_REF_LOW,    // the all-ours quick read at 100 % was below LL_REACH_MIN
    LLF_MOVED       // the car moved during the run
};
enum
{
    LLB_UNTESTED = 0, // not tested (yet)
    LLB_CORE,         // core block - always ours, not tested (unless Test All)
    LLB_NEEDED,       // KEEP OURS: with the car's frame (or none) full lock dropped below LL_REACH_MIN
    LLB_REMOVED,      // the car's frame is fine (or the car doesn't send it and ours isn't needed) -> off
    LLB_HARMFUL       // (no longer produced - kept so old numbers read the same)
};
enum
{
    LLS_BASELINE = 0, // all ours, full sweep
    LLS_POINTS,       // all ours, LL_POINT_CF quick read (the reference)
    LLS_BLOCK,        // one block swapped to the car's, LL_POINT_CF read
    LLS_FINAL,        // confirmation sweep
    LLS_BPK,          // retry: a full sweep (bit 0xFF) or a torque-ceiling hold at 100 % (bit 0xFE, 0CQ)
    LLS_UNLISTED      // unknown car IDs let through: bit = how many IDs, pts = the read
};
struct LongLearnSweep
{
    uint8_t kind;     // LLS_*
    uint8_t bit;      // LLS_BLOCK: block bit; LLS_UNLISTED: number of IDs let through; else 0xFF
    uint8_t verdict;  // LLB_* for block reads, 1 = reached full lock for unlisted reads, 1/0 smooth for sweeps
    bool fixHunting;  // Fix Hunting during this read (0CQ)
    uint16_t bpkNm;   // torque ceiling (bpkCeilingNm) during this read (0CQ)
    uint8_t pts[LL_NPTS]; // point reads (LLS_POINTS / LLS_BLOCK / LLS_UNLISTED), else 0
    LearnScore s;     // full sweeps: the score; point reads: reach = the 100 % point
};
#define LL_MAX_SWEEPS 80
#define LL_NOTES_LEN 200

// The car while a test ran (from the car's CAN and our input wires)
struct LLCarState
{
    uint8_t flags;  // LLST_*
    uint16_t speed; // km/h
    uint16_t rpm;
};
#define LLST_BRAKE_CAN 0x01     // brake pedal (car CAN)
#define LLST_HANDBRAKE_CAN 0x02 // handbrake (car CAN)
#define LLST_ABS_CAN 0x04       // ABS braking (car CAN)
#define LLST_BRAKE_WIRE 0x08    // brake input wire
#define LLST_HANDBRAKE_WIRE 0x10 // handbrake input wire
#define LLST_CHASSIS_CAN 0x80   // the car's CAN was being received

// Unknown car IDs (no block in our table)
enum
{
    LLU_NOT_RUN = 0,  // not reached
    LLU_NONE_SEEN,    // the car sent nothing we don't know (or no car - bench)
    LLU_NO_EFFECT,    // all of them through together: still full lock
    LLU_FOUND,        // the ID(s) in longLearnUnlistedHits cut the lock - now held back
    LLU_COMBINATION   // they cut the lock together but no single half of them does - not narrowed down
};
struct LLUnlistedHit
{
    uint32_t id;     // CAN ID (0xFFFFFFFF = the overflow group of IDs beyond UNLISTED_MAX)
    bool extd;
    uint8_t dlc;
    uint8_t data[8]; // the car's bytes
};

extern volatile bool longLearnActive;
extern volatile bool longLearnCancel;
extern volatile uint8_t longLearnPhase;      // LL_*
extern volatile uint8_t longLearnSweepIdx;   // reads completed so far
extern volatile uint8_t longLearnSweepTotal; // estimated total
extern volatile int16_t longLearnCurrentBit; // block being tested (-1 = none)
extern uint8_t longLearnGenIdx;              // FE_GEN_* the run belongs to
extern uint8_t longLearnGeneration;          // haldexGeneration the run belongs to
extern bool longLearnTestAll;                // also swap the core blocks
extern bool longLearnWasStandalone;          // mode the run was made in
extern uint8_t longLearnBlockResult[64];     // LLB_* per bit
extern LearnScore longLearnBaseline;         // all ours
extern LearnScore longLearnFinal;
extern bool longLearnBaselineValid;
extern bool longLearnFinalValid;
extern uint64_t longLearnMaskStart;          // active mask before the run (restored on cancel)
extern bool longLearnFixHuntingSet;          // the retry turned Fix Hunting on and it was kept
extern uint16_t longLearnBpkStart;           // bpkCeilingNm before the run (restored on cancel / failure)
extern bool longLearnBpkAdjusted;            // the retry's ceiling walk changed bpkCeilingNm and it was kept
extern volatile bool longLearnMoved;         // the car moved: the run was stopped
extern uint8_t longLearnFailReason;          // LLF_* when longLearnPhase == LL_FAILED
extern uint8_t longLearnRefPts[LL_NPTS];     // all-ours quick read
extern bool longLearnInteraction;            // the confirmation failed -> every block left ours
extern LLCarState longLearnStartState;       // the car when the run started
// Per block bit, captured during that block's swap test:
extern bool longLearnCarSent[CAR_BLOCK_SLOTS];        // the car sent this ID during the test
extern uint8_t longLearnCarDlc[CAR_BLOCK_SLOTS];
extern uint8_t longLearnCarBytes[CAR_BLOCK_SLOTS][8]; // the car's frame
extern uint8_t longLearnOurBytes[CAR_BLOCK_SLOTS][8]; // ours (all ours, just before the swap)
extern LLCarState longLearnTestState[CAR_BLOCK_SLOTS]; // the car during the test
// Unknown car IDs
extern uint8_t longLearnUnlistedResult;               // LLU_*
extern uint8_t longLearnUnlistedSeen;                 // how many were seen by that step
extern bool longLearnUnlistedOverflowSeen;
extern LLUnlistedHit longLearnUnlistedHits[HELD_BACK_MAX];
extern uint8_t longLearnUnlistedHitCount;
extern LongLearnSweep longLearnSweeps[LL_MAX_SWEEPS];
extern uint8_t longLearnSweepCount;
extern uint32_t longLearnStartMs;
extern uint32_t longLearnEndMs;
extern char longLearnNotes[LL_NOTES_LEN + 1]; // user chassis/car notes (exported with the report)

// false if already running / not a frame-edit generation. *why gets a reason.
bool startLongLearn(bool testAll, const char **why = nullptr);
void longLearnStopIfMoving(); // called from every Long Learn wait: stops the run if the car moves

// Steering-angle lock-scale telemetry (for the engagement-split display).
bool steeringScaleIsActive();
uint8_t steeringScaleRequestedPct();
uint8_t steeringScaleResultPct();
uint8_t steeringThrottleOverridePct(); // how much of the steering reduction the throttle is cancelling (0-100 %)

// Piecewise-linear steering curve: lock multiplier (0-100) for a steering-wheel
// angle magnitude (deg). Past the last breakpoint the last value holds. Pure.
float steeringCurvePercent(float angle, const uint16_t *arr, const uint8_t *scale, uint8_t count);
// Edge's three-knob taper (start / full / floor) <-> the breakpoint curve.
void steeringTaperFromCurve(const uint16_t *arr, const uint8_t *scale, uint8_t count,
                            uint16_t &startDeg, uint16_t &fullDeg, uint8_t &floorPct);
void steeringCurveFromTaper(uint16_t startDeg, uint16_t fullDeg, uint8_t floorPct,
                            uint16_t arr[steeringArrayCount], uint8_t scale[steeringArrayCount]);

// Geometry-compensated per-corner slip (adopted from OpenHaldex-Edge by Rekt /
// Kile Thomson - see THIRD_PARTY_NOTICES.md). wheelRaw is [FL, FR, RL, RR] in ESP_19
// units; steerWheelTenths is signed steering-wheel angle in 0.1 deg. Returns
// false (and all-zero slipOut) when the car/geometry is degenerate or too slow;
// otherwise fills slipOut[4] with signed slip % per corner. Pure math.
bool computeCornerSlip(const uint16_t wheelRaw[4], int16_t steerWheelTenths,
                         float steeringRatio, uint16_t wheelbaseMm,
                         uint16_t trackFrontMm, uint16_t trackRearMm,
                         uint16_t minSpeedRaw, int8_t slipOut[4]);

// ---- Edge pure seams (host-tested under env:native) --------------------------
// No Arduino / TWAI / NVS symbols in any of these, so test/test_* link against
// the shipped code itself.

// Scale a received Haldex engagement byte to 0..100 %. Unlike Arduino map(),
// raw bytes outside [inMin, inMax] are clamped (below -> 0, above -> 100), so
// the result can never wrap or exceed 100. Returns 0 if inMax <= inMin.
uint8_t scaleHaldexEngagement(uint8_t raw, uint8_t inMin, uint8_t inMax);

// Learn-table lookup: the smallest index i in 0..100 with table[i] >= target.
// When no entry meets target (more lock asked for than was ever learned), the
// index of the FIRST maximum learned engagement (argmax). A hardcoded 100 would
// command the full value for a target the car never learned.
// An all-zero table yields 0.
uint8_t lookupLearnCorrectionFactor(const uint8_t *table, uint8_t target);

// Reduce one learn settle window's samples to the value recorded in the table:
// lower median (a lone pump-overshoot spike or a CAN dropout cannot move it),
// then held at or above prevRecorded (engagement only rises with CF).
// n == 0 returns prevRecorded.
uint8_t learnReduceSamples(const uint8_t *samples, uint8_t n, uint8_t prevRecorded);

// Learn interlock: true when speed (km/h) is at or below learnMaxSpeed. The
// sweep commands up to full lock, so it is refused in a moving car at start and
// aborted if the car moves mid-sweep.
bool learnSpeedOk(uint16_t speedKmh);

// Learn-sweep finalization, called by runLearnSweep under stateMutex.
// Interrupted sweep (cancel or speed abort): restores the pre-sweep snapshot
// into table/valid and returns 103 for a speed abort or currentStep for a plain
// cancel. Completed sweep: valid = any non-zero entry, returns 101 (complete)
// or 102 (complete but no data).
uint8_t learnFinalize(uint8_t *table, bool *valid,
                      const uint8_t *backup, bool backupValid,
                      bool cancelled, bool speedAborted, uint8_t currentStep);

// Speed-disengage window: true when lock is allowed at this speed (at or above
// disengageUnder AND at or below disengageAbove; a bound of 0 disables that
// side). Same test as the two speed bits of lockGateBlocking().
bool speedDisengageOk(uint16_t speed, uint16_t disengageUnder, uint16_t disengageAbove);

// Hysteretic form of speedDisengageOk: sharp entry, but once enabled the gate
// only drops out `hysteresis` units past a bound. hysteresis 0 reduces exactly
// to speedDisengageOk. Proven by tests, not wired in until tuned on a car.
bool disengageGateHysteresis(uint16_t speed, uint16_t disengageUnder, uint16_t disengageAbove,
                             uint16_t hysteresis, bool currentlyEnabled);

// Integrating debounce for a force-mode CAN flag: a raw edge must persist for
// `threshold` consecutive frames before it is accepted. threshold <= 1 accepts
// every edge at once. `counter` is caller-owned scratch state, one per flag.
// Proven by tests, not wired in until tuned on a car.
bool debounceForceFlag(bool raw, bool debounced, uint8_t &counter, uint8_t threshold);

// True when arr[0..count-1] is strictly ascending. The expert map assumes
// ascending speed and throttle axes; the tune upload rejects axes that fail.
bool isStrictlyAscendingU16(const uint16_t *arr, uint8_t count);

// True only when a WPA2-length AP password (>= 8 chars) is set. Until then the
// AP is open, the dashboard forces the first-run password page, and analyzer
// CAN injection is refused.
bool wifiPasswordProvisioned(const char *apPw);

// True when a request path is a phone-OS connectivity probe (Android
// generate_204, Apple hotspot-detect, Windows NCSI, Firefox canonical). The web
// server answers these with a bare 404 so the phone keeps its own mobile data.
// Case- and query-string-insensitive. Null path returns false.
bool isCaptiveProbe(const char *path);

// CAN bus-health predicates ((alerts & mask) != 0) behind isBusFailure and the
// bus-off restart (twai_start_v2).
bool canAlertsIndicateFailure(uint32_t alerts, uint32_t failureMask);
bool canAlertsIndicateRecovered(uint32_t alerts, uint32_t recoveredMask);

// External diagnostic tool detection (auto-pause of our own polling).
// isExternalDiagRequestId: 0x7DF or 0x700-0x71F seen inbound on the chassis bus.
// externalDiagStamp: millis() for storage with 0 kept as "never seen".
// externalDiagActive: a tester was seen within timeoutMs (wrap-safe).
bool isExternalDiagRequestId(uint32_t canId);
uint32_t externalDiagStamp(uint32_t nowMs);
bool externalDiagActive(uint32_t lastSeenMs, uint32_t nowMs, uint32_t timeoutMs);

// NVS init policy for readEEP:
//   seeded                    -> EEP_LOAD_EXISTING
//   legacy data, not seeded   -> EEP_MIGRATE_LEGACY
//   neither                   -> EEP_SEED_DEFAULTS
enum EepInitAction { EEP_LOAD_EXISTING, EEP_MIGRATE_LEGACY, EEP_SEED_DEFAULTS };
EepInitAction eepromInitAction(bool newNsSeeded, bool legacyNsHasData);

// Boot-time mapping from the saved lastMode byte to the drive mode. Valid
// values are 0..5; anything else (a generation number a past bug wrote there)
// falls back to MODE_FWD.
openHaldexMode_t modeFromLastMode(uint8_t lastMode);

// The drive mode that must stay saved when the generation changes: always the
// current one. Generation and mode are separate; this pins it in a test.
uint8_t lastModeAfterGenerationChange(uint8_t currentLastMode, int generation);

// HTTP request-body buffer ownership (ESPAsyncWebServer frees _tempObject with
// plain free()). httpBodyAlloc: one zero-filled malloc(total + 1) block with a
// NUL at `total`; nullptr for total 0, SIZE_MAX or a failed malloc.
// httpBodyWriteChunk: bounds-checked copy that never writes past `total`.
char *httpBodyAlloc(size_t total);
void httpBodyWriteChunk(char *buf, const uint8_t *data, size_t len, size_t index, size_t total);

// ---- Gen5 (MQB) Haldex UDS live data ----------------------------------------
// udsParseSfRdbi: parse an ISO-TP single-frame positive ReadDataByIdentifier
// response for `did`. Returns the number of data bytes copied to `out`, or -1
// for anything else (not a single frame, declared length longer than the
// frame, negative response, other service or DID, too big for outCap).
int udsParseSfRdbi(const uint8_t *data, uint8_t dlc, uint16_t did, uint8_t *out, uint8_t outCap);

// udsScaleMqbDid: per-DID raw -> value scaling, as decoded in V11.00.10 from
// the units' own firmware (see udsDecodeDID in UDS.cpp). Returns false for a
// short payload or an unknown DID, leaving `out` untouched.
bool udsScaleMqbDid(uint16_t did, const uint8_t *payload, uint8_t len, float &out);

// udsTempPlausible: true when a decoded Haldex temperature is in -40..150 degC.
bool udsTempPlausible(float degC);
