#include <OpenHaldexC6_EEP.h>          // include the header for EEPROM/preference functions
#include <OpenHaldexC6_Calculations.h> // for haldexLearnTable and learn globals
#include <OpenHaldexC6_ESPNow.h>       // espNowEnabled / espNowControl / CAN relay rate
#include <OpenHaldexC6_Settings.h>     // vehicle geometry defaults per generation

// Persisted settings: ONE NVS namespace ("openhaldex") with a "seeded" sentinel.
//
// History: the old code called pref.begin() once per setting NAME. Preferences
// ignores a begin() while a namespace is open, so only the FIRST call won and
// every key de-facto lived under that first name ("broadcastOpen"); earlier
// builds ended up under the LAST name ("udsMQBEn") or "learnTable". First-run
// detection also read a key that was never written, so the seed branch never ran.
// readEEP() therefore opens "openhaldex" and, when it is not seeded yet, migrates
// any of those legacy namespaces once. Key names are kept, so an Edge unit
// (already on "openhaldex") and a stock upstream unit (V9 to V11, which stayed on
// "broadcastOpen") both keep their settings. Upstream V11.00.8 fixed the same
// problem by keeping "broadcastOpen"; Edge keeps its own namespace (notes-C).
//
// Every key name must stay at 15 characters or less (NVS limit).

// V11.00.0 one-off settings upgrade, run by runOneOffUpgrades() the first time
// a V11 firmware boots (after the saved frame-edit masks are loaded).
//
// OEM (normal) masks: the job in every non-Stock mode is to achieve the lock %.
// A mask still on the OLD default moves to the new V11 default (lock request byte +
// lock-scaled wheel speeds + Motor_1 demand where used). A mask the user changed
// (by hand or with Long Learn) keeps its extra blocks, but every lock-driving
// block (frameEditLockDriven - incl. the new lock requests) is switched on in it.
//
// Standalone masks: still on the old default -> new default. Otherwise the
// frames the unit needs are switched on (the lock request, and on Gen4 the five
// monitored frames - a missing Motor_5 made it set its own limp bit). Only Gen4
// also switches off the two frames it never reads; the others leave a
// customised mask's extra frames alone (harmless - the unit ignores them).
//
// Learn table: on the VAG units the lock request itself changed in V11 (Bremse_4 /
// ESP_14), so a table learned against the old 0x7F x CF scaling no longer fits.
// It is cleared - run Learn once after the update.
static void migrateSettingsToV11()
{
  DEBUG("EEPROM - upgrading saved settings to V11.00.0...");

  // ----- Gen1 02D (FE_GEN_1): old OEM 0x0F, old standalone 0x0F -----
  if (frameEditMask[FE_GEN_1] == 0x0FULL)
  {
    frameEditMask[FE_GEN_1] = frameEditMaskDefaults[FE_GEN_1]; // -> the current default (V11.00.4: Motor_1, Motor_3, Bremse_1, Bremse_3, Bremse_4)
  }
  frameEditMask[FE_GEN_1] = frameEditMask[FE_GEN_1] | frameEditLockDriven[FE_GEN_1]; // lock-driving blocks on
  if (frameEditMaskSA[FE_GEN_1] == 0x0FULL)
  {
    frameEditMaskSA[FE_GEN_1] = frameEditMaskDefaultsSA[FE_GEN_1]; // -> + Bremse_4 + Motor_2, Motor_3 off
  }
  else
  {
    frameEditMaskSA[FE_GEN_1] = frameEditMaskSA[FE_GEN_1] | (1ULL << 4); // bit 4 Bremse_4 on (the lock request)
    frameEditMaskSA[FE_GEN_1] = frameEditMaskSA[FE_GEN_1] | (1ULL << 5); // bit 5 Motor_2 on (missing = false limp)
  }

  // ----- Gen2 7H0 / 1K0 (FE_GEN_2): old OEM 0x1F, old standalone 0x1FFF -----
  if (frameEditMask[FE_GEN_2] == 0x1FULL)
  {
    frameEditMask[FE_GEN_2] = frameEditMaskDefaults[FE_GEN_2]; // -> the current default (V11.00.4: V10's blocks back on)
  }
  frameEditMask[FE_GEN_2] = frameEditMask[FE_GEN_2] | frameEditLockDriven[FE_GEN_2]; // lock-driving blocks on
  if (frameEditMaskSA[FE_GEN_2] == 0x1FFFULL)
  {
    frameEditMaskSA[FE_GEN_2] = frameEditMaskDefaultsSA[FE_GEN_2]; // -> Motor_3 / Bremse_9 / Bremse_10 off (not received)
  }
  else
  {
    frameEditMaskSA[FE_GEN_2] = frameEditMaskSA[FE_GEN_2] | (1ULL << 5); // bit 5 Bremse_4 on (the lock request)
  }

  // ----- Gen4 0BR (FE_GEN_4): old OEM 0x3F, old standalone 0xFFF -----
  if (frameEditMask[FE_GEN_4] == 0x3FULL)
  {
    frameEditMask[FE_GEN_4] = frameEditMaskDefaults[FE_GEN_4]; // -> the current default (V11.00.4: V10's blocks back on)
  }
  frameEditMask[FE_GEN_4] = frameEditMask[FE_GEN_4] | frameEditLockDriven[FE_GEN_4]; // lock-driving blocks on
  frameEditMaskSA[FE_GEN_4] = frameEditMaskSA[FE_GEN_4] | 0x1F000ULL;  // bits 12-16 on: Motor_2, Motor_5, Bremse_5, Bremse_8, Getriebe_1
  frameEditMaskSA[FE_GEN_4] = frameEditMaskSA[FE_GEN_4] | (1ULL << 5); // bit 5 Bremse_4 on (the lock request)
  frameEditMaskSA[FE_GEN_4] = frameEditMaskSA[FE_GEN_4] & ~(1ULL << 9);  // bit 9 Bremse_11 off (Gen4 doesn't read it)
  frameEditMaskSA[FE_GEN_4] = frameEditMaskSA[FE_GEN_4] & ~(1ULL << 10); // bit 10 Kombi_2 off (Gen4 doesn't read it)

  // ----- Gen5 0CQ / VAQ (FE_GEN_50): old OEM 0xFF -----
  // The VAQ (gen 52) shares this mask, so a VAQ unit keeps its saved (bench-proven)
  // OEM mask - only the lock-driving blocks are made sure of.
  if (haldexGeneration != 52)
  {
    if (frameEditMask[FE_GEN_50] == 0xFFULL || frameEditMask[FE_GEN_50] == 0x3FFULL)
    {
      frameEditMask[FE_GEN_50] = frameEditMaskDefaults[FE_GEN_50]; // -> the current default (V11.00.4: V10's blocks back on)
    }
  }
  frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] | frameEditLockDriven[FE_GEN_50]; // lock-driving blocks on
  // Standalone default stays all-on (shared with the VAQ); just make sure the lock request is on
  frameEditMaskSA[FE_GEN_50] = frameEditMaskSA[FE_GEN_50] | (1ULL << 4); // bit 4 ESP_14 on (the lock request)

  // ----- Gen5 0AY (FE_GEN_51): old OEM 0x0F, old standalone 0x3FFFF -----
  if (frameEditMask[FE_GEN_51] == 0x0FULL)
  {
    frameEditMask[FE_GEN_51] = frameEditMaskDefaults[FE_GEN_51]; // -> the current default (V11.00.4: V10's blocks back on)
  }
  frameEditMask[FE_GEN_51] = frameEditMask[FE_GEN_51] | frameEditLockDriven[FE_GEN_51]; // lock-driving blocks on
  if (frameEditMaskSA[FE_GEN_51] == 0x3FFFFULL)
  {
    frameEditMaskSA[FE_GEN_51] = frameEditMaskDefaultsSA[FE_GEN_51]; // -> + Getriebe_1, unread frames off
  }
  else
  {
    frameEditMaskSA[FE_GEN_51] = frameEditMaskSA[FE_GEN_51] | (1ULL << 18); // bit 18 Getriebe_1 on (new)
    frameEditMaskSA[FE_GEN_51] = frameEditMaskSA[FE_GEN_51] | (1ULL << 2);  // bit 2 Bremse_4 on (the lock request)
  }

  // ----- Learn table: the VAG lock requests changed, so the old table no longer fits -----
  if (haldexGeneration == 1 || haldexGeneration == 2 || haldexGeneration == 4 ||
      haldexGeneration == 50 || haldexGeneration == 51)
  {
    if (haldexLearnTableValid)
    {
      haldexLearnTableValid = false; // run Learn again after the update
      DEBUG("EEPROM - V11 lock request change: old learn table cleared, run Learn again");
    }
  }

  DEBUG("EEPROM - upgraded saved settings to V11.00.0!");
}

// Generations whose lock request (what a given lock % sends) changed in the 2026-11-27 lock-path fixes: a learn
// table recorded before maps the OLD request, so the "lp1127" one-off clears it.
static bool lockRequestChangedGeneration(uint8_t generation)
{
  switch (generation)
  {
  case 52: // VAQ: linear ESP_14 Quer request (was the (target + 20) / 2 curve)
  case 50: // 0CQ: ESP_19 speeds 0 km/h (were lock-scaled, which heated its temperature model and lowered byte 2)
  case 4:  // Gen4: lock % of the clutch capacity (was 0..14000 for 1-99 %)
  case 2:  // Gen2: per-unit 7H0 / 1K0 scale
  case 3:  // Volvo P2 facelift: torque-field table (was the concave 0xBC scale)
  case 21: // Volvo P2 pre-facelift: rpm is a gate now (the lock % was in the rpm field)
  case 45: // Ford Kuga: engine torque is the lever (7000 Nm at any % before)
  case 53: // Volvo SPC: lock-path frames filled in, 100 % = 0x0C95
    return true;
  default:
    return false;
  }
}

// Every one-off upgrade flag. A fresh (seeded) install already has the current
// defaults, so all of them are marked done there.
static const char *const ONE_OFF_FLAGS[] = {"v11Mig", "v1104G1", "v1104Gx", "lp1127", "p1oem16"};

// Mark every one-off upgrade done in `pref`. Called only after
// persistSettingsToPref() has saved the upgraded settings, so a power cut in
// between leaves the flags unset and the upgrades run again on the next boot.
static void markOneOffUpgradesDone()
{
  for (const char *flag : ONE_OFF_FLAGS)
    pref.putBool(flag, true);
}

// The upstream one-off upgrades, in upstream's order. Each runs once: its flag
// is read from `src` (the settings namespace, or the legacy namespace being
// migrated). No flag is written here: the caller persists the settings, then
// calls markOneOffUpgradesDone(). Returns true when any upgrade ran (its flag
// was missing), whether or not it changed a value.
static bool runOneOffUpgrades(Preferences &src)
{
  bool changed = false;
  for (const char *flag : ONE_OFF_FLAGS)
    if (!src.getBool(flag, false))
      changed = true; // an upgrade runs below: its flag has to be written afterwards

  // V11.00.0 one-off upgrade (OEM code spec, documents/haldex-binaries/).
  if (!src.getBool("v11Mig", false))
  {
    migrateSettingsToV11();
    changed = true;
  }

  // V11.00.4 one-off fix (Gen1 02D, OEM mode). The V11.00.0 upgrade above switched
  // Motor_3 and Bremse_1 off, and with the car's own Bremse_1 reaching the 02D a parked
  // Gen1 stopped at ~42 % and dropped on the brake pedal. Switch both back on, as V10
  // had them. A Gen1 learn table was recorded against that cap, so it's cleared too.
  if (!src.getBool("v1104G1", false))
  {
    frameEditMask[FE_GEN_1] = frameEditMask[FE_GEN_1] | (1ULL << 1); // bit 1 Motor_3 on (as V10)
    frameEditMask[FE_GEN_1] = frameEditMask[FE_GEN_1] | (1ULL << 2); // bit 2 Bremse_1 on (as V10)
    changed = true;
    if (haldexGeneration == 1 && haldexLearnTableValid)
    {
      haldexLearnTableValid = false; // learned under the ~42 % cap - run Learn again
      DEBUG("EEPROM - V11.00.4 Gen1 fix: old learn table cleared, run Learn again");
    }
  }

  // V11.00.4 one-off fix for the other generations (OEM mode), same reason as Gen1:
  // V11.00.0 switched off frame edits V10 had on - on the spec's word, not a bench test -
  // and let the car's brake bits / brake pressure reach the unit. Switch V10's blocks
  // back on. A learn table for these generations is cleared (recorded with the old
  // frames). A VAQ (gen 52) keeps its saved mask, as the V11.00.0 upgrade did.
  // Separate from "v1104G1" so a Gen1 that already ran that one doesn't lose its new learn table.
  if (!src.getBool("v1104Gx", false))
  {
    frameEditMask[FE_GEN_2] = frameEditMask[FE_GEN_2] | (1ULL << 1); // Gen2 bit 1 Motor_3 on (as V10)
    frameEditMask[FE_GEN_2] = frameEditMask[FE_GEN_2] | (1ULL << 2); // Gen2 bit 2 Bremse_1 on (as V10)
    frameEditMask[FE_GEN_2] = frameEditMask[FE_GEN_2] | (1ULL << 3); // Gen2 bit 3 Bremse_2 on (as V10)
    frameEditMask[FE_GEN_4] = frameEditMask[FE_GEN_4] | (1ULL << 0); // Gen4 bit 0 LW_1 on (as V10)
    frameEditMask[FE_GEN_4] = frameEditMask[FE_GEN_4] | (1ULL << 2); // Gen4 bit 2 Bremse_1 on (as V10)
    frameEditMask[FE_GEN_4] = frameEditMask[FE_GEN_4] | (1ULL << 3); // Gen4 bit 3 Bremse_2 on (as V10)
    if (haldexGeneration != 52)
    {
      frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] | (1ULL << 1); // 0CQ bit 1 Getriebe_11 on (as V10)
      frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] | (1ULL << 5); // 0CQ bit 5 ESP_10 on (as V10)
      frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] | (1ULL << 6); // 0CQ bit 6 ESP_05 on (as V10)
      frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] | (1ULL << 7); // 0CQ bit 7 EPB_01 on (as V10)
    }
    frameEditMask[FE_GEN_51] = frameEditMask[FE_GEN_51] | (1ULL << 0); // 0AY bit 0 Motor_1 on (as V10)
    frameEditMask[FE_GEN_51] = frameEditMask[FE_GEN_51] | (1ULL << 3); // 0AY bit 3 LW_1 on (as V10)
    changed = true;
    if ((haldexGeneration == 2 || haldexGeneration == 4 || haldexGeneration == 50 || haldexGeneration == 51) &&
        haldexLearnTableValid)
    {
      haldexLearnTableValid = false; // learned with the old frames - run Learn again
      DEBUG("EEPROM - V11.00.4 fix: old learn table cleared, run Learn again");
    }
  }

  // 2026-11-27 one-off (lock-path audit, documents/haldex-binaries/leaf_trace/lockpath_<unit>.md). Default changes
  // that are not "required" blocks, so frameEditKeepRequired() can't bring them to a saved mask:
  //  - Gen4 OEM: Bremse_3 (4) OFF - our equal wheel speeds hid real slip from the 0BR's plate heat model and its
  //    300 C cut-out (lockpath_gen4_0br #1). A safety item, so it is applied to saved masks once.
  //  - 0CQ / VAQ OEM: ESP_19 (0) OFF - same reason as Gen4 Bremse_3 (the car's real slip feeds the 0CQ's clutch-
  //    temperature model, lockfix_gen5_0cq_speeds).
  //  - Gen1 both modes: Kombi_1 (6) ON - our b1.1 = Follow Handbrake; without it the 02D's own wire / the car's
  //    Kombi_1 opened the clutch on a handbrake pull at our fake 12.8 km/h (lockpath_gen1_02d F3).
  // A learn table on a generation whose lock request changed in this release is cleared (it maps the old request).
  if (!src.getBool("lp1127", false))
  {
    frameEditMask[FE_GEN_4] = frameEditMask[FE_GEN_4] & ~(1ULL << 4);   // Gen4 OEM Bremse_3 = the car's
    frameEditMask[FE_GEN_50] = frameEditMask[FE_GEN_50] & ~(1ULL << 0); // 0CQ / VAQ OEM ESP_19 = the car's (real slip for its clutch-temperature model)
    frameEditMask[FE_GEN_1] = frameEditMask[FE_GEN_1] | (1ULL << 6);    // Gen1 OEM Kombi_1 ours
    frameEditMaskSA[FE_GEN_1] = frameEditMaskSA[FE_GEN_1] | (1ULL << 6); // Gen1 standalone Kombi_1 ours
    changed = true;
    if (lockRequestChangedGeneration(haldexGeneration) && haldexLearnTableValid)
    {
      haldexLearnTableValid = false; // learned against the old lock request - run Learn again
      DEBUG("EEPROM - 2026-11-27 lock-path fix: old learn table cleared, run Learn again");
    }
  }

  // V11.00.16 one-off (Volvo P1, gen 31): OEM mode outside Stock now sends our lock inputs (torque, rpm,
  // wheel / road speed, brake, handbrake, pulse counters - frameEditMaskDefaults). A saved P1 OEM mask still
  // on the old default (0 = untouched passthrough in every mode) moves to the new default; a mask someone
  // changed keeps its choices (frameEditKeepRequired already switched torque / rpm / speeds on).
  // A P1 car also gets Follow Brake on (the brake opens the clutch, as stock); it can be switched off.
  if (!src.getBool("p1oem16", false))
  {
    if ((frameEditMask[FE_GEN_VOLVO_P1] & ~frameEditLockDriven[FE_GEN_VOLVO_P1]) == 0)
    {
      frameEditMask[FE_GEN_VOLVO_P1] = frameEditMaskDefaults[FE_GEN_VOLVO_P1]; // old default (only the forced blocks) -> new default
      changed = true;
    }
    if (haldexGeneration == GEN_VOLVO_P1 && !followBrake)
    {
      followBrake = true; // P1 default: follow the brake
      changed = true;
    }
  }

  return changed;
}

// Namespace holding the previous layout, probed read-only. "haldexGen" is written
// by every prior firmware, so its presence marks a real install. "broadcastOpen"
// is also where stock upstream V11 keeps everything.
static bool legacyNamespaceHasData(Preferences &legacy, bool &opened)
{
  static const char *const candidates[] = {"broadcastOpen", "udsMQBEn", "learnTable"};
  opened = false;
  for (const char *ns : candidates)
  {
    if (legacy.begin(ns, true))
    {
      if (legacy.isKey("haldexGen"))
      {
        opened = true;
        return true;
      }
      legacy.end();
    }
  }
  return false;
}

// Load one frame-edit mask set. V11.00.1: the masks are one 8-byte number per
// generation, and the list got longer (spare V12 slot + Volvo P1, then Volvo P3,
// Ford, Land Rover). A save from an older version (an Edge v9.01 save has the
// V9 count) has fewer numbers: load the ones it has and give the new generations
// their defaults, so nobody loses their frame-edit choices. Returns true when
// defaults were filled in.
static bool loadMaskSet(Preferences &src, const char *key, uint64_t *masks, const uint64_t *defaults)
{
  const size_t savedLen = src.getBytesLength(key);
  const uint8_t savedSlots = savedLen / sizeof(uint64_t);
  if (savedSlots > 0 && savedSlots <= FE_GEN_COUNT && savedLen == savedSlots * sizeof(uint64_t))
  {
    src.getBytes(key, masks, savedSlots * sizeof(uint64_t));
    bool filled = false;
    for (uint8_t i = savedSlots; i < FE_GEN_COUNT; i++)
    {
      masks[i] = defaults[i]; // generation added since that save: use its default
      filled = true;
    }
    return filled;
  }
  for (uint8_t i = 0; i < FE_GEN_COUNT; i++)
    masks[i] = defaults[i]; // no (or a broken) save: use the defaults
  return true;
}

// Load every persisted setting from one open Preferences handle into the runtime
// globals. Shared by the normal-run LOAD path (source = the 'openhaldex'
// namespace) and the one-time legacy MIGRATE path (read-only legacy handle) so
// the two cannot drift apart. Missing keys keep the compiled default. Where Edge
// and upstream stored the same setting under different keys, Edge's key wins and
// upstream's is the fallback. Returns true when something was repaired or filled
// in and should be persisted. Does NOT map lastMode to state.mode; the caller
// does that once.
static bool loadSettingsFrom(Preferences &src)
{
  bool changed = false;

  broadcastOpenHaldexOverCAN = src.getBool("broadcastOpen", false);      // load broadcast setting
  isStandalone = src.getBool("isStandalone", false);                     // load standalone setting
  useCANifAvailable = src.getBool("useCANifAvail", false);               // load use CAN if available setting
  disableController = src.getBool("disableControl", false);              // load controller disable
  followBrake = src.getBool("followBrake", false);                       // load follow brake
  followHandbrake = src.getBool("followHandbrake", false);               // load follow handbrake
  invertBrake = src.getBool("invertBrake", false);                       // load invert brake
  invertHandbrake = src.getBool("invertHandbrake", false);               // load invert handbrake
  followABS = src.getBool("followABS", true);                            // load follow ABS (default on - the Haldex's own safety)
  tcForceMode = src.getBool("tcForceMode", false);                       // load tc force mode
  extBtnForceMode = src.getBool("extBtnForceMode", false);               // load ext button force mode
  hazardForceMode = src.getBool("hazardForceMode", false);               // load hazard force mode
  disableOnboardButton = src.getBool("dsbOnboardBtn", false);            // load disable onboard button
  disableExternalButton = src.getBool("dsbExtBtn", false);               // load disable external button
  fixHunting = src.getBool("fixHunting", false);                         // load Motor_11 BPK-mode toggle
  dangerZoneEnabled = src.getBool("dangerZone", false);                  // load Danger Zone (full-duty 50:50)
  bpkCeilingNm = src.getUShort("bpkCeilNm", 220);                        // load BPK per-car lock calibration (Nm)
  src.getString("llNotes", longLearnNotes, sizeof(longLearnNotes));      // load Long Learn notes (empty if absent)
  if (src.getBytesLength("heldBack") == sizeof(heldBackIds))
    src.getBytes("heldBack", heldBackIds, sizeof(heldBackIds));          // V11.00.7: car IDs Long Learn keeps from the Haldex
  canSleepEnabled = src.getBool("canSleepEn", true);                     // load CAN-wake light sleep enable
  canSleepAggressive = src.getBool("canSleepAggr", false);               // load aggressive CAN sleep enable
  lpWakeThresholdFps = src.getUShort("lpWakeFps", 1100);                 // load LP wake threshold (fps)
  sleepCalState = src.getUChar("sleepCal", SLEEP_CAL_NONE);              // load sleep auto-setup state
  sleepCalAvgFps = src.getUShort("sleepCalAvg", 0);                      // load parked-bus average (fps)
  espNowEnabled = src.getBool("espNowOn", true);                         // load gauges over ESP-NOW (default on)
  espNowControl = src.getBool("espNowCtl", true);                        // load gauge control over ESP-NOW (default on)
  espNowSetRelayRate(src.getUChar("canRelay", 0));                       // load CAN frame relay to gauges (default off)
  benchMode = src.getBool("benchMode", false);                           // load bench mode
  bleEnabled = src.getBool("bleEn", true);                               // load BLE enable
  blePasskey = src.getUInt("blePasskey", 0);                             // load BLE pairing code (0 = generate)
  ledBrightness = src.getUChar("ledBrightness", ledBrightnessDefault);   // load LED brightness

  // Per-car corner-slip geometry. Edge keys first (slipWb...), then upstream's
  // (slipWheelbase...), else the compiled default.
  slipWheelbaseMm = src.isKey("slipWb") ? src.getUShort("slipWb", slipWheelbaseMm)
                                        : src.getUShort("slipWheelbase", slipWheelbaseMm);
  slipTrackFrontMm = src.isKey("slipTf") ? src.getUShort("slipTf", slipTrackFrontMm)
                                         : src.getUShort("slipTrackFront", slipTrackFrontMm);
  slipTrackRearMm = src.isKey("slipTr") ? src.getUShort("slipTr", slipTrackRearMm)
                                        : src.getUShort("slipTrackRear", slipTrackRearMm);
  slipSteeringRatio = src.isKey("slipRatio") ? src.getFloat("slipRatio", slipSteeringRatio)
                                             : src.getFloat("slipSteerRatio", slipSteeringRatio);
  slipMinSpeedRaw = src.getUShort("slipMin", slipMinSpeedRaw);

  otaUpdate = src.getBool("otaUpdate", false);                          // load OTA update flag
  haldexGeneration = src.getUChar("haldexGen", 1);                      // load haldex generation with default
  if (haldexGeneration == 5)
  {
    haldexGeneration = 50; // migrate legacy Gen5 -> Gen5 (0CQ)
    changed = true;
  }
  // 2026-12-01: a unit set up from an erased flash (web installer) saved generation 0 on its first boot -
  // haldexGeneration had no starting value. 0 has no frame blocks: OEM mode passed the car's frames untouched
  // (no pump with the engine off), standalone sent no Gen1 bus, the Frame Editing card said "Not available",
  // and the web dropdown still showed Gen1. Anything not in the list (42 = serial-lab bench only) -> Gen1, saved.
  if (!isSupportedGeneration(haldexGeneration) && haldexGeneration != 42)
  {
    DEBUG("EEPROM - saved generation %u is not valid, set to Gen1", (unsigned)haldexGeneration);
    haldexGeneration = 1;
    changed = true;
  }
  udsApplyDefaultIds(); // UDS pair follows the generation from boot (0x71E/0x788 for the VAQ)
  // V11.00.14: a unit still on the old one-for-all geometry (Audi TT Mk3, also
  // what a first boot saved) gets its generation's car instead. Typed-in figures stay.
  vehicleGeometryFollowGeneration(0, haldexGeneration);

  tcForceModeValue = src.getUChar("tcFMV", 2);                          // load TC force mode value (default 50:50)
  hazardForceModeValue = src.getUChar("hazFMV", 2);                     // load Hazard force mode value
  extBtnForceModeValue = src.getUChar("extFMV", 2);                     // load ExtBtn force mode value
  lastMode = src.getUChar("lastMode", 0);                               // load last mode with default
  disableThrottle = src.getUChar("disableThrottle", 0);                 // load throttle disable with default
  state.pedalThreshold = disableThrottle;                               // apply throttle disable to state
  disengageUnderSpeed = src.getUShort("disengageUSpeed", 0);            // load disengage under speed
  disengageAboveSpeed = src.getUShort("disengageASpeed", 0);            // load disengage above speed
  src.getBytes("speedArray", &speedArray, sizeof(speedArray));          // read speed array bytes
  src.getBytes("throttleArray", &throttleArray, sizeof(throttleArray)); // read throttle array bytes
  src.getBytes("lockArray", &lockArray, sizeof(lockArray));             // read lock array bytes
  for (uint8_t t = 0; t < throttleArrayCount; t++)                       // V11.00.12: a cell is 0-100, never more
    for (uint8_t sp = 0; sp < speedArrayCount; sp++)
      if (lockArray[t][sp] > 100)
        lockArray[t][sp] = 100;
  lockPTMask = src.getULong64("lockPT", 0) & LOCK_PT_ALL;               // Expert PT cells (missing on older saves = none)
  haldexLearnTableValid = src.getBool("learnOK", false);                // read learn table valid flag
  if (haldexLearnTableValid)
  {
    src.getBytes("learnTbl", haldexLearnTable, sizeof(haldexLearnTable)); // read learn table bytes
  }
  src.getString("wifiPwd", wifiPassword, sizeof(wifiPassword)); // load WiFi AP password
  src.getString("wifiSsid", wifiSsid, sizeof(wifiSsid));        // load WiFi AP SSID
  if (wifiSsid[0] == '\0')                                      // legacy installs: missing key
  {
    strncpy(wifiSsid, wifiHostNameDefault, sizeof(wifiSsid) - 1); // restore factory default
  }
  src.getString("wifiStaSsid", wifiStaSsid, sizeof(wifiStaSsid));        // home-network SSID (missing = "" = bridge mode off)
  src.getString("wifiStaPwd", wifiStaPassword, sizeof(wifiStaPassword)); // home-network password
  liveDiagEnabled = src.getBool("udsMQBEn", false);                 // load live-diagnostics enable (legacy key name)
  forceModesPriority = src.getUChar("forceModesPrio", 0);           // load force-modes priority
  driveModeForce = src.getBool("driveModeFM", false);               // load drive mode select force mode (default off)
  if (src.getBytesLength("driveModeFMV") == sizeof(driveModeForceValue))
    src.getBytes("driveModeFMV", driveModeForceValue, sizeof(driveModeForceValue)); // drive mode table (keep defaults if absent)

  // Lock ramp times are milliseconds for a full travel. Prefer the ms keys; if
  // only the %/s key is present (a unit seeded on older firmware, a stock
  // upstream unit, or a legacy namespace migration) convert it once.
  // Re-persisted under the ms key.
  if (src.isKey("lockReleaseMs"))
    lockReleaseRampMs = src.getUShort("lockReleaseMs", 500);        // load lock release ramp (ms)
  else
    lockReleaseRampMs = lockRampMsFromRate(src.getFloat("lockReleaseRate", 120.0f)); // migrate %/s
  if (src.isKey("lockEngageMs"))
    lockEngageRampMs = src.getUShort("lockEngageMs", 0);            // load lock engage ramp (ms)
  else
    lockEngageRampMs = lockRampMsFromRate(src.getFloat("lockEngageRate", 0.0f));      // migrate %/s
  lockReleaseEnabled = src.getBool("lockReleaseEn", true);          // load lock release enable

  // Steering lock taper: the breakpoint curve is the one implementation. A unit
  // that stored the Edge v8 three-knob taper (steerGain*) and no curve yet gets
  // the equivalent curve built from it, so the setting carries over.
  steeringScaleEnabled = src.isKey("steerScaleEn") ? src.getBool("steerScaleEn", true)
                                                   : src.getBool("steerGainEn", true);
  if (src.getBytesLength("steerArray") == sizeof(steeringArray) &&
      src.getBytesLength("steerScale") == sizeof(steeringLockScaleArray))
  {
    src.getBytes("steerArray", &steeringArray, sizeof(steeringArray));                   // breakpoints (deg)
    src.getBytes("steerScale", &steeringLockScaleArray, sizeof(steeringLockScaleArray)); // 0-100 % multipliers
  }
  else if (src.isKey("steerGainStart"))
  {
    steeringCurveFromTaper(src.getUShort("steerGainStart", 45), src.getUShort("steerGainFull", 180),
                           src.getUChar("steerGainFloor", 50), steeringArray, steeringLockScaleArray);
  }
  steeringThrottleOverrideEnabled = src.getBool("steerThrEn", false);                           // steering throttle override (missing = off)
  steeringThrottleOverrideStart = src.getUChar("steerThrLo", STEERING_THROTTLE_START_DEFAULT); // override start %
  steeringThrottleOverrideFull = src.getUChar("steerThrHi", STEERING_THROTTLE_FULL_DEFAULT);   // override full %
  if (steeringThrottleOverrideFull > 100 || steeringThrottleOverrideStart >= steeringThrottleOverrideFull)
  {
    steeringThrottleOverrideStart = STEERING_THROTTLE_START_DEFAULT; // bad saved pair: back to the defaults
    steeringThrottleOverrideFull = STEERING_THROTTLE_FULL_DEFAULT;
    changed = true;
  }

  // Frame-edit masks (which CAN frame blocks are ours, per generation and mode)
  if (loadMaskSet(src, "feMask", frameEditMask, frameEditMaskDefaults))
    changed = true;
  if (frameEditMask[FE_GEN_50] == 0x000003FFULL)
  {
    frameEditMask[FE_GEN_50] = frameEditMaskDefaults[FE_GEN_50]; // migrate old 0CQ normal default: Motor_14/ESP_07 passthrough
    changed = true;
  }
  if (loadMaskSet(src, "feMaskSA", frameEditMaskSA, frameEditMaskDefaultsSA))
    changed = true;
  // V11.00.5 Volvo Gen4 (P3): the blocks the unit can't run without are kept on,
  // whatever was saved (shared with the config restore, /api/backup).
  if (frameEditKeepRequired())
    changed = true;

  return changed;
}

// Persist every runtime-global setting into the canonical 'openhaldex' handle
// (`pref`). Shared by the first-run SEED path (globals hold the compiled
// defaults), the legacy MIGRATE path, the LOAD path after a repair, and the
// periodic writeEEP task, so the namespace ends up identical whichever way it
// was filled. Multi-field structures are snapshotted under stateMutex first, so
// a persisted table is never one caught mid-update (the mutex does not exist
// yet during readEEP, which runs before any task). The NVS layer skips writes
// of unchanged values.
//
// V11.00.8 rule, one implementation: while a Learn or Long Learn runs, the
// values it changes temporarily (half-built table, "every block ours", test
// values) are not written, so a power cut mid-run keeps the last finished state.
static void persistSettingsToPref()
{
  static uint8_t snapSpeed[sizeof(speedArray)];
  static uint8_t snapThrottle[sizeof(throttleArray)];
  static uint8_t snapLock[sizeof(lockArray)];
  static uint8_t snapLearn[sizeof(haldexLearnTable)];
  static uint8_t snapSteer[sizeof(steeringArray)];
  static uint8_t snapSteerScale[sizeof(steeringLockScaleArray)];
  static uint64_t snapMask[FE_GEN_COUNT];
  static uint64_t snapMaskSA[FE_GEN_COUNT];
  static uint32_t snapHeld[HELD_BACK_MAX];
  bool snapLearnValid;
  uint64_t snapPT;
  uint8_t snapDisableThrottle;
  uint16_t snapDisengageUnder;
  uint16_t snapDisengageAbove;
  uint16_t snapReleaseMs, snapEngageMs;
  uint8_t snapThrStart, snapThrFull;
  bool snapThrEnabled;
  uint16_t snapWb, snapTf, snapTr, snapMin;
  float snapRatio;
  bool learnRunning;
  if (stateMutex != nullptr)
    xSemaphoreTake(stateMutex, portMAX_DELAY);
  learnRunning = haldexLearnActive || longLearnActive;
  memcpy(snapSpeed, speedArray, sizeof(speedArray));
  memcpy(snapThrottle, throttleArray, sizeof(throttleArray));
  memcpy(snapLock, lockArray, sizeof(lockArray));
  memcpy(snapLearn, haldexLearnTable, sizeof(haldexLearnTable));
  memcpy(snapSteer, steeringArray, sizeof(steeringArray));
  memcpy(snapSteerScale, steeringLockScaleArray, sizeof(steeringLockScaleArray));
  memcpy(snapMask, frameEditMask, sizeof(snapMask));
  memcpy(snapMaskSA, frameEditMaskSA, sizeof(snapMaskSA));
  memcpy(snapHeld, heldBackIds, sizeof(snapHeld));
  snapLearnValid = haldexLearnTableValid;
  snapPT = lockPTMask;
  snapDisableThrottle = disableThrottle;
  snapDisengageUnder = disengageUnderSpeed;
  snapDisengageAbove = disengageAboveSpeed;
  snapReleaseMs = lockReleaseRampMs;
  snapEngageMs = lockEngageRampMs;
  snapThrStart = steeringThrottleOverrideStart;
  snapThrFull = steeringThrottleOverrideFull;
  snapThrEnabled = steeringThrottleOverrideEnabled;
  snapWb = slipWheelbaseMm;
  snapTf = slipTrackFrontMm;
  snapTr = slipTrackRearMm;
  snapRatio = slipSteeringRatio;
  snapMin = slipMinSpeedRaw;
  if (stateMutex != nullptr)
    xSemaphoreGive(stateMutex);

  pref.putBool("broadcastOpen", broadcastOpenHaldexOverCAN); // broadcast setting
  pref.putBool("isStandalone", isStandalone);                // standalone setting
  pref.putBool("useCANifAvail", useCANifAvailable);          // use CAN if available setting
  pref.putBool("disableControl", disableController);         // controller disable
  pref.putBool("followBrake", followBrake);                  // follow brake
  pref.putBool("followHandbrake", followHandbrake);          // follow handbrake
  pref.putBool("invertBrake", invertBrake);                  // invert brake
  pref.putBool("invertHandbrake", invertHandbrake);          // invert handbrake
  pref.putBool("followABS", followABS);                      // follow ABS
  pref.putBool("tcForceMode", tcForceMode);                  // tc force mode
  pref.putBool("extBtnForceMode", extBtnForceMode);          // ext button force mode
  pref.putBool("hazardForceMode", hazardForceMode);          // hazard force mode
  pref.putBool("dsbOnboardBtn", disableOnboardButton);       // disable onboard button
  pref.putBool("dsbExtBtn", disableExternalButton);          // disable external button
  if (!learnRunning)
  {
    pref.putBool("fixHunting", fixHunting);    // Motor_11 BPK-mode toggle
    pref.putUShort("bpkCeilNm", bpkCeilingNm); // BPK per-car lock calibration (Nm)
  }
  pref.putBool("dangerZone", dangerZoneEnabled);             // Danger Zone (full-duty 50:50)
  pref.putString("llNotes", longLearnNotes);                 // Long Learn chassis/car notes
  pref.putBool("canSleepEn", canSleepEnabled);               // CAN-wake light sleep enable
  pref.putBool("canSleepAggr", canSleepAggressive);          // aggressive CAN sleep enable
  pref.putUShort("lpWakeFps", lpWakeThresholdFps);           // LP wake threshold (fps)
  pref.putUChar("sleepCal", sleepCalState);                  // sleep auto-setup state
  pref.putUShort("sleepCalAvg", sleepCalAvgFps);             // parked-bus average (fps)
  pref.putBool("espNowOn", espNowEnabled);                   // gauges over ESP-NOW
  pref.putBool("espNowCtl", espNowControl);                  // gauge control over ESP-NOW
  pref.putUChar("canRelay", espNowRelayRate());              // CAN frame relay to gauges
  pref.putBool("benchMode", benchMode);                      // bench mode
  pref.putBool("bleEn", bleEnabled);                         // BLE enable
  pref.putUInt("blePasskey", blePasskey);                    // BLE pairing code
  pref.putUChar("ledBrightness", ledBrightness);             // LED brightness

  pref.putBool("otaUpdate", otaUpdate);                      // OTA update flag
  pref.putUChar("haldexGen", haldexGeneration);              // haldex generation
  pref.putUChar("tcFMV", tcForceModeValue);                  // TC force mode value
  pref.putUChar("hazFMV", hazardForceModeValue);             // Hazard force mode value
  pref.putUChar("extFMV", extBtnForceModeValue);             // ExtBtn force mode value
  pref.putUChar("lastMode", lastMode);                       // last used mode
  pref.putUChar("disableThrottle", snapDisableThrottle);     // throttle disable
  pref.putUShort("disengageUSpeed", snapDisengageUnder);     // disengage under speed
  pref.putUShort("disengageASpeed", snapDisengageAbove);     // disengage above speed
  pref.putBytes("speedArray", snapSpeed, sizeof(snapSpeed));          // speed array
  pref.putBytes("throttleArray", snapThrottle, sizeof(snapThrottle)); // throttle array
  pref.putBytes("lockArray", snapLock, sizeof(snapLock));             // lock array
  pref.putULong64("lockPT", snapPT);                                  // Expert PT cells (V11.00.12)
  if (!learnRunning)
  {
    pref.putBool("learnOK", snapLearnValid); // learn table valid flag
    if (snapLearnValid)
    {
      pref.putBytes("learnTbl", snapLearn, sizeof(snapLearn)); // learn table bytes
    }
  }
  pref.putString("wifiPwd", wifiPassword);        // WiFi AP password
  pref.putString("wifiSsid", wifiSsid);           // WiFi AP SSID
  pref.putString("wifiStaSsid", wifiStaSsid);     // home-network (bridge mode) SSID
  pref.putString("wifiStaPwd", wifiStaPassword);  // home-network password
  pref.putBool("udsMQBEn", liveDiagEnabled);      // live-diagnostics enable (legacy key name)
  pref.putUChar("forceModesPrio", forceModesPriority); // force-modes priority order
  pref.putBool("driveModeFM", driveModeForce);                                     // drive mode select force mode
  pref.putBytes("driveModeFMV", driveModeForceValue, sizeof(driveModeForceValue)); // drive mode table
  pref.putUShort("lockReleaseMs", snapReleaseMs); // lock release ramp (ms)
  pref.putUShort("lockEngageMs", snapEngageMs);   // lock engage ramp (ms)
  pref.putBool("lockReleaseEn", lockReleaseEnabled); // lock release enable
  pref.putBool("steerScaleEn", steeringScaleEnabled); // steering-scale enable
  pref.putBytes("steerArray", snapSteer, sizeof(snapSteer));           // steering breakpoints
  pref.putBytes("steerScale", snapSteerScale, sizeof(snapSteerScale)); // steering lock-scale
  pref.putBool("steerThrEn", snapThrEnabled);  // steering throttle override enable
  pref.putUChar("steerThrLo", snapThrStart);   // steering throttle override start %
  pref.putUChar("steerThrHi", snapThrFull);    // steering throttle override full %
  pref.putUShort("slipWb", snapWb);       // slip geometry: wheelbase
  pref.putUShort("slipTf", snapTf);       // slip geometry: front track
  pref.putUShort("slipTr", snapTr);       // slip geometry: rear track
  pref.putFloat("slipRatio", snapRatio);  // slip geometry: steering ratio
  pref.putUShort("slipMin", snapMin);     // slip geometry: min speed
  if (!learnRunning)
  {
    pref.putBytes("heldBack", snapHeld, sizeof(snapHeld));     // car IDs Long Learn keeps from the Haldex
    pref.putBytes("feMask", snapMask, sizeof(snapMask));       // frame-edit masks
    pref.putBytes("feMaskSA", snapMaskSA, sizeof(snapMaskSA)); // standalone frame-edit masks
  }
}

void readEEP() // function to read stored preferences into runtime variables
{              // start readEEP
#if detailedDebugEEP
  DEBUG("EEPROM initialising!"); // debug: EEPROM init start
#endif

  if (!pref.begin("openhaldex", false)) // open the one canonical namespace (read/write)
  {
    // NVS partition inaccessible (corrupt or full): boot on in-memory defaults.
    DEBUG("[EEP] pref.begin failed - booting on defaults");
    return;
  }
  const bool seeded = pref.isKey("seeded"); // first-run sentinel (a missing key => not seeded)

  // Read-only peek at the previous layout through a SEPARATE handle so the old
  // namespace is never disturbed. Only looked at when we are not seeded yet.
  Preferences legacy;
  bool legacyOpen = false;
  const bool legacyHas = !seeded && legacyNamespaceHasData(legacy, legacyOpen);

  switch (eepromInitAction(seeded, legacyHas)) // single LOAD/MIGRATE/SEED decision point
  {
  case EEP_LOAD_EXISTING: // normal run: load stored values from the canonical namespace
  {
    bool changed = loadSettingsFrom(pref);
    const bool upgraded = runOneOffUpgrades(pref);
    if (changed || upgraded)
    {
      persistSettingsToPref(); // something was repaired or upgraded: write it back once
    }
    if (upgraded)
    {
      markOneOffUpgradesDone(); // after the save (R3-05)
    }
    break;
  }
  case EEP_MIGRATE_LEGACY: // one-time: carry a prior install's settings forward, then mark seeded
#if detailedDebugEEP
    DEBUG("Migrating legacy NVS namespace..."); // debug: legacy migration
#endif
    loadSettingsFrom(legacy);     // pull the old device's settings into the runtime globals
    runOneOffUpgrades(legacy);    // the upgrades that old firmware had not run yet
    persistSettingsToPref();      // write them into "openhaldex" so the legacy namespace is no longer needed
    // Every upgrade has now run, on the old firmware or just now: record all
    // five in "openhaldex", so the next boot (LOAD) does not run them again on
    // V11 settings (R3-01). After the save (R3-05).
    markOneOffUpgradesDone();
    // Gen2 KWP login memory (UDS.cpp reads it lazily from `pref`): a unit that
    // recorded a refused login keeps it, so it never tries a wrong key again.
    if (legacy.isKey("g2LoginNrc"))
      pref.putUChar("g2LoginNrc", legacy.getUChar("g2LoginNrc", 0));
    if (legacy.isKey("g2LoginSeed"))
      pref.putUInt("g2LoginSeed", legacy.getUInt("g2LoginSeed", 0));
    if (legacy.isKey("g2LoginKey"))
      pref.putUInt("g2LoginKey", legacy.getUInt("g2LoginKey", 0));
    pref.putBool("seeded", true); // sentinel: this device is now seeded; never migrate again
    break;
  case EEP_SEED_DEFAULTS: // first ever run on a blank device: write the compiled defaults
#if detailedDebugEEP
    DEBUG("First run..."); // debug: first run detected
#endif
    persistSettingsToPref();  // globals still hold the compiled defaults
    markOneOffUpgradesDone(); // a fresh install already has the current defaults
    pref.putBool("seeded", true); // sentinel: subsequent boots take the LOAD path
    break;
  }

  if (legacyOpen)
  {
    legacy.end(); // done with the read-only legacy handle; `pref` stays open
  }

  // Map the (now-populated) lastMode to the runtime enum for every path. The
  // mapping is a pure seam (modeFromLastMode), host-tested; an out-of-range
  // stored byte falls back to MODE_FWD.
  state.mode = modeFromLastMode(lastMode);
  if (isStandalone && state.mode == MODE_STOCK && !disableController)
  {
    state.mode = MODE_FWD; // V11.00.12: standalone has no Stock (older firmware could save it)
  }

  // Write the normalized value back into lastMode so the raw stored byte can
  // never leak downstream (the settings API reports it; the standalone mode-0
  // path casts it directly). Also self-heals a device already carrying a corrupt
  // byte (a generation number 41/50/51 written by an old bug): the next
  // writeEEP persists the sane 0-5 value.
  lastMode = (uint8_t)state.mode;

#if detailedDebugEEP
  DEBUG("EEPROM initialised with...");                                                           // debug: print loaded prefs
  DEBUG("    Broadcast OpenHaldex over CAN: %s", broadcastOpenHaldexOverCAN ? "true" : "false"); // debug broadcast
  DEBUG("    Standalone mode: %s", isStandalone ? "true" : "false");                             // debug standalone
  DEBUG("    Follow handbrake: %s", followHandbrake ? "true" : "false");                         // debug handbrake
  DEBUG("    Follow brake: %s", followBrake ? "true" : "false");                                 // debug brake
  DEBUG("    Haldex Generation: %d", haldexGeneration);                                          // debug haldex gen
  DEBUG("    Force Mode TC/Haz/Ext: %d/%d/%d", tcForceModeValue, hazardForceModeValue, extBtnForceModeValue);
  DEBUG("    Last Mode: %d", lastMode);                      // debug last mode
  DEBUG("    Disable Under Speed: %d", disengageUnderSpeed); // debug disengage under speed
  DEBUG("    Disable Above Speed: %d", disengageAboveSpeed); // debug disengage above speed
  DEBUG("    System Update on Reboot: %d", otaUpdate);       // debug ota update flag
#endif
}

void writeEEP(void *arg) // task function to periodically write preferences
{                        // start writeEEP
  while (1)              // loop forever in task
  {
    stackwriteEEP = uxTaskGetStackHighWaterMark(NULL); // record stack high watermark

#if detailedDebugEEP
    DEBUG("Writing EEPROM..."); // debug: writing prefs
#endif

    persistSettingsToPref(); // update EEP (the NVS layer skips writes of unchanged values)

    vTaskDelay(eepRefresh / portTICK_PERIOD_MS); // wait before next write
  } // end while
} // end writeEEP

// ---- On-device map slot library --------------------------------------------
// Slots persist in the "ohmaps" NVS namespace, one blob + one name string per
// slot (keys "b0".."b4" / "n0".."n4"). A slot is free when its name key is
// absent or empty. Each op opens its own short-lived handle so this code never
// shares the settings `pref` handle used by writeEEP. Expert PT cells are kept
// per slot under "p0".."p4" (the 49-bit mask, same layout as the live "lockPT"
// key). A slot saved without PT cells (or before they were stored) has no "p"
// key and loads with none.

#define MAP_NS "ohmaps"

// One slot's tune, packed for a single NVS blob write/read.
struct MapSlotBlob
{
  uint16_t speed[speedArrayCount];
  uint8_t throttle[throttleArrayCount];
  uint8_t lock[throttleArrayCount][speedArrayCount];
};

static void mapSlotKeys(uint8_t idx, char blobKey[4], char nameKey[4])
{
  snprintf(blobKey, 4, "b%u", (unsigned)idx);
  snprintf(nameKey, 4, "n%u", (unsigned)idx);
}

static void mapSlotPtKey(uint8_t idx, char ptKey[4])
{
  snprintf(ptKey, 4, "p%u", (unsigned)idx);
}

// The one occupancy test for list and load: a non-empty name and a blob that
// reads back at exactly the current size, through a real getBytes() (not
// getBytesLength(), which can disagree with getBytes()). A wrong-size blob
// (older layout or partial write) reads as free, so a fresh Save reclaims it.
static bool mapSlotRead(Preferences &mp, uint8_t idx, MapSlotBlob &blob, char outName[MAP_NAME_MAX])
{
  char blobKey[4], nameKey[4];
  mapSlotKeys(idx, blobKey, nameKey);
  if (!mp.isKey(nameKey) || !mp.isKey(blobKey))
    return false;
  if (mp.getBytes(blobKey, &blob, sizeof(blob)) != sizeof(blob))
    return false;
  String n = mp.getString(nameKey, "");
  strncpy(outName, n.c_str(), MAP_NAME_MAX - 1);
  outName[MAP_NAME_MAX - 1] = '\0';
  return outName[0] != '\0'; // an empty name means the slot was deleted
}

void mapSlotNames(char names[MAP_SLOT_COUNT][MAP_NAME_MAX])
{
  for (uint8_t i = 0; i < MAP_SLOT_COUNT; i++)
    names[i][0] = '\0';

  Preferences mp;
  if (!mp.begin(MAP_NS, true)) // read-only; absent namespace = all slots free
    return;

  for (uint8_t i = 0; i < MAP_SLOT_COUNT; i++)
  {
    // Same test as mapSlotLoad(), so list and load never disagree.
    MapSlotBlob probe;
    if (!mapSlotRead(mp, i, probe, names[i]))
      names[i][0] = '\0';
  }
  mp.end();
}

bool mapSlotLoad(uint8_t idx,
                 uint16_t outSpeed[speedArrayCount],
                 uint8_t outThrottle[throttleArrayCount],
                 uint8_t outLock[throttleArrayCount][speedArrayCount],
                 char outName[MAP_NAME_MAX],
                 bool *outHasPT, uint64_t *outPT)
{
  if (idx >= MAP_SLOT_COUNT)
    return false;

  Preferences mp;
  if (!mp.begin(MAP_NS, true))
    return false;

  MapSlotBlob blob;
  char name[MAP_NAME_MAX];
  const bool ok = mapSlotRead(mp, idx, blob, name);
  if (ok)
  {
    memcpy(outSpeed, blob.speed, sizeof(blob.speed));
    memcpy(outThrottle, blob.throttle, sizeof(blob.throttle));
    memcpy(outLock, blob.lock, sizeof(blob.lock));
    memcpy(outName, name, MAP_NAME_MAX);
    char ptKey[4];
    mapSlotPtKey(idx, ptKey);
    const bool hasPT = mp.isKey(ptKey); // absent on slots saved without PT cells
    if (outHasPT)
      *outHasPT = hasPT;
    if (outPT)
      *outPT = hasPT ? (mp.getULong64(ptKey, 0) & LOCK_PT_ALL) : 0;
  }
  mp.end();
  return ok;
}

bool mapSlotSave(uint8_t idx, const char *name,
                 const uint16_t inSpeed[speedArrayCount],
                 const uint8_t inThrottle[throttleArrayCount],
                 const uint8_t inLock[throttleArrayCount][speedArrayCount],
                 bool hasPT, uint64_t pt)
{
  if (idx >= MAP_SLOT_COUNT || name == nullptr || name[0] == '\0')
    return false;

  MapSlotBlob blob;
  memcpy(blob.speed, inSpeed, sizeof(blob.speed));
  memcpy(blob.throttle, inThrottle, sizeof(blob.throttle));
  memcpy(blob.lock, inLock, sizeof(blob.lock));

  Preferences mp;
  if (!mp.begin(MAP_NS, false)) // read/write
    return false;

  char blobKey[4], nameKey[4];
  mapSlotKeys(idx, blobKey, nameKey);

  char safeName[MAP_NAME_MAX];
  strncpy(safeName, name, MAP_NAME_MAX - 1);
  safeName[MAP_NAME_MAX - 1] = '\0';

  char ptKey[4];
  mapSlotPtKey(idx, ptKey);

  bool ok = mp.putBytes(blobKey, &blob, sizeof(blob)) == sizeof(blob);
  if (ok)
  {
    // PT cells: stored when given, else removed so an older slot's cells
    // can't come back under a new tune.
    if (hasPT)
      ok = mp.putULong64(ptKey, pt & LOCK_PT_ALL) == sizeof(uint64_t);
    else if (mp.isKey(ptKey))
      mp.remove(ptKey);
  }
  if (ok)
    ok = mp.putString(nameKey, safeName) > 0;
  mp.end();
  return ok;
}

bool mapSlotDelete(uint8_t idx)
{
  if (idx >= MAP_SLOT_COUNT)
    return false;

  Preferences mp;
  if (!mp.begin(MAP_NS, false))
    return true; // namespace never existed - nothing to delete

  char blobKey[4], nameKey[4];
  mapSlotKeys(idx, blobKey, nameKey);
  char ptKey[4];
  mapSlotPtKey(idx, ptKey);
  if (mp.isKey(ptKey))
    mp.remove(ptKey);
  if (mp.isKey(blobKey))
    mp.remove(blobKey);
  if (mp.isKey(nameKey))
    mp.remove(nameKey);
  mp.end();
  return true;
}
