# Changelog

All notable changes to OpenHaldex Edge are listed here.

Edge is a fork of Forbes Automotive's OpenHaldex-C6. From v11.01.0 it is built on
upstream V11.00.18; the v9.01.0 line was built on upstream V9.00.6 and the v8.00.x
entries further down on upstream V8.00.2. The older entries stay as history.
Upstream's own features are Forbes's work and the credited pull request authors',
so they are listed once, under the Edge version that brought them in, and not
repeated version by version.

---

## v11.01.0-beta1 - unreleased

> Merges Forbes's V11.00.18: Volvo, SAAB, Ford Kuga and Land Rover generations, the V11 lock path, fault codes, drive mode force and Expert PT cells. OTA from beta3. Run Learn again after updating.

### Updating

v9.01.0-beta3 to v11.01.0-beta1 is an OTA update. The partition table (`src/partitions_4mb.csv`) is unchanged and settings are kept. Install it from the Update tab, which writes the web UI first and then the firmware, or give Update from a File the merged image.

On the first boot the five one-off upgrades from upstream V11 run once (`v11Mig`, `v1104G1`, `v1104Gx`, `lp1127`, `p1oem16`). Saved frame block choices move to V11's defaults: a mask still on an old default takes the new one, the blocks V11 needs to set the lock are switched on, and a VAQ keeps its saved OEM mask. The learn table is cleared on Gen1, Gen2, Gen4, 0CQ, 0AY and VAQ, so run Learn Haldex again before you use a lock mode. A GM Gen4 keeps its table. A unit still on the Audi TT Mk3 geometry moves to its generation's default car; geometry you typed in is kept.

The home WiFi bridge can no longer join a WPA3-only router. WPA2 and mixed WPA2/WPA3 routers still work. This is the cost of the smaller Espressif libraries that the V11 firmware needs to fit (see Changed).

The first page load after the update fetches the new web UI shell, because the service worker cache name now follows the firmware version.

Nothing in v11.01.0 has been tested by Edge on a bench or in a car yet: it compiles and the 356 native tests pass.

From Edge v8, or from an upstream build older than V9.00.5, the first flash is still over USB, as described under v9.01.0-beta1.

### Added

From upstream V9.00.7 to V11.00.18 (Forbes Automotive, with pull requests from Luca C). Upstream marks many of these as bench-tested only or not yet tested on a car; that status is given where it applies.

New cars:

- **Volvo and SAAB.** Volvo P2 pre-facelift (21) and facelift (3), Volvo P1 S40 / V50 (31), Volvo P3 (43), SAAB 9-3 XWD (44) and the Volvo Gen5 SPC unit (53). Most are early and Standalone only. Upstream proved the P3 on a bench unit in Standalone and OEM mode, and the P1's normal-mode lock inputs (V11.00.16) still wait for a car test.
- **CAN speed follows the generation.** The pre-facelift P2 runs both buses at 250 kbit/s. Changing to or from it saves the generation and restarts the controller (V10.00.0).
- **Ford Kuga Mk1 (45).** Driven through the unit's own torque strategy (V11.00.11, V11.00.15). Upstream's bench unit never built pressure, so proportional lock is not confirmed.
- **Land Rover Freelander 2 / Evoque (46).** Built from the unit's own firmware with no car log yet. Upstream lists it as untested (V11.00.13).
- **Chassis signals on non-VW cars.** Speed, throttle, rpm, brake and handbrake are read on the GM and Ford generations, and on the Volvos and the SAAB where the decode is known, so Expert mode and the speed and throttle limits work there (V10.00.0 onwards).

Lock control:

- **V11 lock path.** Every generation's lock request was rebuilt from what the OEM unit's code reads (V11.00.0, traced again in V11.00.13 and V11.00.15). A 100% request sends each unit's own full-lock value. Upstream found that its V9 code sent the clutch-open byte to a Gen4 asked for full lock.
- **One rule for frame blocks.** A block that is on sends the Haldex our whole frame for that ID and holds the car's copy back. A block that is off passes the car's frame untouched. The rule is the same in OEM and Standalone mode (V11.00.7), and blocks a unit needs cannot be switched off (V11.00.14, V11.00.15).
- **Stock passthrough on every generation.** The brake and handbrake follow edits no longer touch the car's frames in Stock or in an Expert PT area (V11.00.13).
- **Follow ABS.** On by default: the clutch opens while the ABS is braking. Follow Handbrake also opens the clutch while the handbrake is on, and the invert options flip only the input wire (V11.00.0).
- **Drive mode force (MQB).** The car's drive mode select can force a mode on the 0CQ, the 0AY on MQB and the VAQ, read from Charisma_07 or Charisma_01, with profile numbers from jilleb/MQB-FPA (V10.00.1). Upstream checked the reading against its logs and has not driven the forcing on a car.
- **Lock gate reasons.** When a speed, throttle, handbrake or ABS gate holds lock at 0%, the dashboard names the setting (V10.00.2, Luca C, PR #54).
- **Expert PT cells.** A PT cell hands that area of the map back to the car's own Haldex strategy, as Stock does. In Edge you select cells and press PT. In Standalone a PT cell asks for 0% (V11.00.12, requested by Jakub).
- **Drag editing.** Hold a point on the lock map surface or the steering curve and slide it. Restore buttons and an Unsaved changes marker came with it (V11.00.12).
- **Steering throttle override.** Off by default. Above a pedal threshold the steering scale gives the lock back, for rally use (V11.00.6).
- **Long Learn rebuilt.** It first proves the unit reaches full lock with every frame ours, then swaps each block to the car's frame one at a time, and finds and holds back up to four unknown car IDs that cut the lock (V11.00.7).
- **Learn in any mode.** Learn runs with the ignition on in Stock, FWD or a lock mode, and Long Learn runs in Stock (V11.00.15).
- **Learn table cleared on a generation change** from the web UI or a gauge, since the table belongs to the unit it was learned on (V11.00.14).

Diagnostics:

- **Fault codes.** Read and clear the Haldex module's codes on the Diagnostics tab: UDS on the 0CQ, 0AY, VAQ, Volvo SPC and Land Rover, KWP2000 over TP2.0 on Gen2 and Gen4, Volvo D2 on the P2, P3 and P1, and Ford KWP2000 on the Kuga (V11.00.5 to V11.00.18). Upstream proved it on a Volvo P3 bench unit; the VAG readers have not been run against a module yet.
- **Live diagnostics relabelled from the units' firmware** (V11.00.10). Gen5 shows two module temperature sensors, the clutch torque applied and the axle speed difference. Gen4 adds pump duty and current. Gen2 reads the measured oil pressure and logs in to the pump and valve groups; the login fix in V11.00.17 is not car-tested. The Kuga and the Volvos have their own readouts.
- **Engine temperatures.** Coolant and oil temperature tiles on the PQ and MQB cars (V11.00.4, V11.00.16).
- **Faster live data.** Live Data Refresh updates the live tiles, the gauge and the lock graph up to 10 times a second from the new `/api/live` (V11.00.4).
- **Haldex warnings.** Each generation's health bits are decoded, and a Haldex Warning card names what the unit reports, such as limp or over-temperature (V11.00.0). The Haldex state legend reads the state byte as a number (V10.00.1).
- **CAN Test.** The IDs each bus receives, and a loop test with the two CAN ports wired together (V11.00.12).
- **Bench self-test.** Hold the mode button while powering up: the LED steps through its colours, then runs the CAN loop test once a second (V11.00.18).

Gauges and tools:

- **CAN relay to gauges.** The car's frames can be relayed over ESP-NOW to a can2gauge (V9.00.7). Upstream had not tested it on hardware.
- **Gauge commands.** A gauge can also switch Standalone and Use CAN if Available (V11.00.5).
- **Fuller backup.** The backup file carries every generation's frame blocks, the held-back IDs and the learn table through `/api/backup`, and an import checks each step (V11.00.14).
- **Vehicle geometry per generation.** Each generation has a default car, with a button to go back to it (V11.00.14).
- **Release fit check.** The Update tab hides releases that cannot fit this flash layout (V10.00.2).
- **`tools/can_capture.py`.** Records and compares CAN traffic from a laptop through the analyzer (Luca C, PR #60).
- **Installation & Assembly Manual** in `docs/` (Markdown and PDF), with the 8-pin and 6-pin harness drawings and the V3 enclosure files. <!-- deslop-ignore -->
- **Serial lab bench commands.** `FAULTS` and `FAULTSCLR`, 32 `TXADD` slots with counters, `TXMUTE`, and the `MON` / `TX` raw frame bridge (V11.00.5 to V11.00.18).

### Changed

- A 100% request on a unit with a learn table sends the unit's full-lock value. Below 100%, Edge keeps its table lookup, which picks the first correction factor that reaches the table's highest engagement.
- Espressif's libraries are rebuilt smaller through `custom_sdkconfig` (upstream V11.00.1 and V11.00.2): no library log text, no crash dump and no WPA3 support. With all of V11 merged the app uses 1,521,572 bytes, 82.9% of the 0x1C0000 slot, against 1,714,022 bytes (93.4%) for v9.01.0-beta3. The build has its own PlatformIO core folder (`C:/.platformio-openhaldex`), and the first build there rebuilds the libraries once, which takes a while.
- The CAN interrupt runs from IRAM, so a settings save or an update no longer drops frames, and upstream's queues of 256 transmit and 512 receive frames replace Edge's 64 and 128 (V11.00.6).
- The web UI image stores the UI script gzipped as `ui.js.gz`, next to a small plain `app.js` and a plain `index.html`, so v9 firmware still accepts the image during the guided update. The packed web UI is 228,693 bytes and the image fits the unchanged 0x70000 LittleFS partition.
- Analyzer Mode (SavvyCAN) no longer switches the controller off. The chosen mode keeps running, and the frames sent to the Haldex are logged next to its replies (V11.00.18). Pick Stock for a stock capture. The 0x6B0 broadcast still stops in Analyzer Mode.
- The 0x6B0 broadcast goes out only with Broadcast over CAN on and the Haldex heard in the last 5 seconds, so it no longer keeps a parked car awake (V11.00.2, Luca C, PR #56).
- An update checks that the car is safe once at the start and again before the restart, and the mode no longer blocks it; the update switches to Stock itself (V11.00.2, Luca C, PR #57, and V11.00.12).
- Gen5 live data uses upstream's scaling: fin temperature offset 22757, pump current less the unit's fixed 5 mA, and pump voltage (0x2BE9) as one byte x 0.1 V. That replaces the little-endian 0x2BE9 reading from v9.01.0-beta2. Edge's stricter frame length check stays in front of the decode.
- Map slots store the Expert PT cells. A slot saved before this release loads with no PT cells.
- Restoring a backup file made before V11 leaves the frame blocks as the unit has them, and the import result says so. Replaying the old V9 defaults would switch the 0CQ ESP_19 and Gen4 Bremse_3 blocks back on, which V11 turned off for the units' clutch temperature models.
- The release ramp set through upstream's %/s key (Bluetooth and upstream backup files) is capped at 1000 ms like the millisecond setting, and 500 %/s or more means an instant release, so reading the value and writing it back keeps an instant release instant.
- `/api/tune` and map slot saves answer 400 for a cell or axis that is not a whole number, and refuse lock values above 100 (upstream clamps them).
- `tools/openhaldex_config.py` can sign in for use over the home network, restores the ramps through Edge's millisecond keys, and carries the steering taper, throttle override, engage ramp and slip speed keys. Map slots stay out of the tool.
- The README and THIRD_PARTY_NOTICES are brought up to V11, with the MQB-FPA credit.
- The native test suite has 356 tests, with new tests for the V11 lock request of every VAG unit.

### Fixed

From upstream (Forbes Automotive):

- Uptime past 24.8 days no longer turns the CAN health flags off (V11.00.7).
- The external button's Hold: Force Mode ends when the button is released (V11.00.8).
- A unit set up from blank flash no longer saves generation 0, and a unit already on 0 repairs itself at boot (V11.00.16).
- Gen1 in OEM mode is no longer capped near 41% lock when parked (V11.00.4).
- The UDS poller reconnects after a generation change or a dropped session (V11.00.8).
- Analyzer frames with a length code of 9 to 15 no longer overrun the buffers (V11.00.8).
- The Volvo P3 chassis decode runs, so Follow Brake, Follow ABS and the speed and throttle limits act on it (V11.00.8).

Found and fixed by Edge during the merge:

- The serial lab `GEN` command is refused while the car is moving and clears the learn table, as the web UI and gauge paths do.
- Serial lab `CF OFF` during a Learn can no longer get the unfinished table saved as invalid.
- Learn and Long Learn hold off low power while they run.
- The chassis bus stall reboot waits while an OTA upload is running.
- Analyzer injection is decided per client connection, so a later serial session cannot widen what a WiFi client was allowed.
- A unit moving from stock upstream V11 firmware runs the one-off upgrades once only. The upgrade flags are written after the upgraded settings are saved, and the Gen2 login memory comes across too.

### Removed

- The 0CQ Launch PWM floor setting (`esp14MinFloorPct`): the Calibrate slider, the API field, the saved key, the backup key and the serial lab `FLOOR` command. Since upstream V11.00.0 the 0CQ ESP_14 request sends Min equal to Max, an exact request, so no frame reads the floor any more. The old saved value stays in flash unused, and a backup file that carries it imports with the key ignored.
- Edge's Long Learn tolerance compare and noise floor, replaced by upstream's V11.00.7 Long Learn.

### Kept from Edge

One state mutex around shared state, now also held by the V11 frame builders and lock path. The Learn and Long Learn speed interlock (refused above 5 km/h, and stopped above 5 km/h even with the chassis bus gone), the table restore on abort, and the median sample reduction. CAN stall recovery, 250 ms receive timeouts, CAN controllers that are never power-gated, and automatic light sleep off. The web access rules: forced AP password, sign-in over the home network, checks in the body handler, body limits and the first-run setup page. One settings store (`openhaldex`), with a stock upstream unit migrated once. One-file OTA with Edge's feed and release channels. Bench Mode that switches itself off once CAN is seen. The bare 404 for phone connectivity probes. The release build with debug output off. Engage and release ramps in milliseconds, map slots, and Edge's web UI with upstream's new cards ported into it.

### Not taken

Forbes's `Releases/` folder (Edge publishes through tagged GitHub releases and the `ota` branch feed), the Discord workflow, and upstream's UI themes. The "Release source" switch on the Update tab is not ported: it would let a unit install Forbes's official firmware, which reads its settings from a different store (`broadcastOpen`), so a unit switched across would start on defaults, or on whatever an older official install left there.

### Notes

- The serial lab raw frame commands (`TX`, `TX0`, `TXADD`, `OVR`, `TXMUTE`, `MON`) are as upstream has them and are not limited in release builds or while the car moves. Whether to gate them is still open.
- `include/OpenHaldexC6_ver.h` has the V11.01.0 block.

---

## v9.01.0-beta3 - 2026-10-11

> Newer build toolchain, smaller AsyncTCP stack, a README brought up to date with upstream V9.00.6, and a fix to the Update tab hint on mobile data. OTA from beta2.

### Updating

beta2 to beta3 is an OTA update. The partition table is unchanged and settings are kept.

### Changed

- Build toolchain: pioarduino platform 54.03.20 to 55.03.312 (Arduino 3.3.12, IDF 5.5.5), as in Forbes's V9.00.6. Building needs PlatformIO Core 6.2.0 or newer. Same code, flash use of the app goes from 1,616,129 to 1,714,022 bytes (88.1% to 93.4% of the 0x1C0000 slot) and RAM from 59,736 to 60,560 bytes.
- AsyncTCP task stack set to 8192 bytes (`CONFIG_ASYNC_TCP_STACK_SIZE`) instead of the 16 KB library default, which frees 8 KB of heap. The `Async TCP` library is ignored so the mathieucarbou one is used.
- README rewritten to match upstream V9.00.6: overview and hardware, purchase link, status LED, the change-mode request and broadcast frame in their own section, low power mode in three layers with the sleep set-up steps, and more detail on live diagnostics and SavvyCAN over USB.

### Fixed

- The Update tab hint and the README disagreed about mobile data. On the module's own WiFi the phone normally keeps mobile data, so the GitHub check works as it is. Home WiFi is the fallback for phones that still drop it, and for updating from a laptop at home.
- README: the low power section said the CPU light-sleeps. Edge turns automatic light sleep off on purpose; the text now says so.

---

## v9.01.0-beta2 - 2026-10-10

> Merges Forbes's V9.00.6: BLE boot-loop fix, much less RAM, a faster per-block Long Learn, sleep auto-setup and ESP-NOW gauges. An OTA update from beta1.

### Updating

beta1 to beta2 is an OTA update. The partition table (`src/partitions_4mb.csv`) is unchanged, so use the update page (merged image or release channel) and no USB flash is needed. Settings are kept: the new keys default on first boot.

### Added

From upstream V9.00.6 and V9.00.5 (Forbes Automotive):

- **Boot-loop guard for Bluetooth.** If the Bluetooth controller fails to start (the C6 logs `ble ll env init error code:-13`), Bluetooth stays off until the next reboot and the rest of the module carries on. Before, the module crashed about a second after WiFi came up. Free heap is logged just before the start.
- **Long Learn reworked.** The lock-driven blocks are always sent (an optional switch tests them too). All blocks on must give a smooth 100% sweep first, and two reads at 20, 40, 70 and 100% lock set a noise level. Each extra block is then switched off on its own and read at those points (before, blocks were removed one after another and judged against a shrinking set). A confirmation sweep with all the no-effect blocks off together must match, or every block is left on and the run is flagged. If the reference is not smooth or too noisy the run stops with a reason. About 6 to 8 minutes on Gen5. The Gen5 BPK step is kept, and the packing and ceiling it settles on are kept when the run finishes.
- **Sleep auto-setup.** An armed module waits for the car to be left parked (ignition off, read from Klemmen_Status_01), measures the chassis frame rate for 15 minutes, sets the wake threshold just above it and turns CAN Sleep on. New switch under CAN Sleep on the Settings tab.
- **Gauges over WiFi (ESP-NOW).** Live state broadcast for a Forbes can2gauge CAN gauge, plus signed commands (mode, generation, learn, controller on and off). The signing key is the WiFi password. Two switches in a new card on the Diagnostics tab, both on by default.
- **Danger Zone through the torque request.** The pump duty on the 0CQ follows the Motor_11 torque, so Danger Zone now raises that ceiling to 320 Nm (serial lab `DANGERNM`) at a full lock request. It no longer pins the ESP_14 Min band.
- **Pump voltage (UDS 0x2BE9)** is read as little-endian, 0.1 V per count. The old reading showed an impossible 20.5 V.

### Changed

- **Less RAM.** The Freenove WS2812 library (a 24 KB static LED buffer for one LED) is replaced by a small `OneLed` class on the core's LED writer. The ten standalone frame tasks are one scheduler task. Task stacks were resized from measured use (updateTriggers 3072, broadcastOpenHaldex 2048). `debugMemory` logs heap and per-task stack headroom in developer builds; release builds keep it off.
- The Long Learn tracker and report on the web UI show the new phases, the per-block deviation, the noise level and the stop reason.
- Line endings are LF in the repo (upstream #49).

### Kept from Edge

CAN queues at 128 and 64 frames, the state mutex around every frame builder (the scheduler takes it for each one), the speed interlock and restore-on-abort in Long Learn, Edge's drive-mode fix on generation change, the light-sleep lock, Stock passthrough, the web access rules, map slots, one-file OTA, Edge's web UI, icons and manifest, and platform 54.03.20.

### Not taken

Forbes's `Releases/` binaries (Edge publishes through tagged GitHub releases), the Discord workflow, upstream's themes, and the AsyncTCP stack cut that upstream's notes mention but never put in `platformio.ini`.

---

## v9.01.0-beta1 - 2026-10-06

> Edge rebuilt on Forbes V9: Home WiFi, Bluetooth for DashCAN, Long Learn, Backup & Restore, OTA from GitHub, plus Edge's UI and safety work. First v9 flash is over USB.

### Added

From upstream V9.00.0 and its follow-up pull requests, now part of Edge (credit to
Forbes Automotive, and to louij2 and danati for their pull requests):

- **Long Learn** (Calibrate tab). Automated frame-block learning: a baseline sweep
  with every block on, Gen5 torque-ceiling remediation when the baseline is not
  smooth, then each extra block removed one at a time, and a confirmation sweep on
  the final set. Live tracker, chassis notes saved on the unit and a `.txt` report.
- **Frame blocks.** Switch individual edited CAN frames on or off per generation,
  with Reset to Defaults.
- **Gen5 VAQ** (generation 52), and Gen2/Gen4 handbrake read from CAN.
- **Live Diagnostics** with KWP2000 over TP2.0 for Gen2/Gen4 next to UDS for Gen5.
  It pauses itself while a VCDS/ODIS-style tool is on the bus.
- **Home WiFi (bridge mode).** The module can also join a home or garage network as
  a client. The scan is asynchronous, and it looks for the home network for 20 s
  after starting, then once every 5 minutes (louij2, PR #39).
- **Backup & Restore** on the Diagnostics tab and `tools/openhaldex_config.py`:
  export and import the Expert tune, map slots, frame blocks, settings and WiFi
  names as JSON. Passwords are never written to the file (louij2, PR #39).
- **Bench Mode.** Holds the WiFi up on the bench. It clears itself when either CAN
  bus shows traffic and cannot be switched on while CAN is live (louij2, PR #39).
- **Bluetooth LE for the DashCAN app.** Live data, mode and controller on/off,
  driving settings and Haldex diagnostics from the phone, with first-phone-free
  pairing and a 6-digit code for later phones (danati, PR #44).
- **Update tab with Update from GitHub.** Check for releases, pick a version,
  stable / Latest build channels, optional beta and older versions, six-stage
  progress, rollback warnings (PR #43). Rollback protection on the new firmware, and
  a recovery page when the web UI will not mount.
- **PCB, enclosure, BOM and documents** folders are now in this repo, as published
  by Forbes Automotive.

Added by Edge for v9.01.0:

- **Web access rule for the home network.** A browser reaching the module through
  your router must sign in: user `admin`, password the WiFi password, on every page
  and every `/api` and `/ota` request. The module's own access point stays open to
  anything that joined it.
- **First-run password.** A fresh unit shows only a setup page until a WiFi password
  of 8 to 64 characters is set. There is no open-network option afterwards.
- **Analyzer gate.** Host-to-CAN injection from SavvyCAN is refused until the
  password is set, and for any client that came in through the home network.
- **Phone connectivity probes get a bare 404**, so a phone keeps its mobile data
  while joined to the car.
- **Update from a File takes one file.** `/ota/update` classifies the upload: the
  merged image (split by flash offset into the app slot and web UI partition), a
  bare `firmware.bin`, or a bare `littlefs.bin`. Offsets come from the running
  partition table. Bootloader, partition table and settings bytes in a merged file
  are never written.
- **Map slots on the module.** `/api/maps`, `/api/maps/get`, `/api/maps/save` and
  `/api/maps/delete`: five named slots, with the same checks as `/api/tune`.
- **Car geometry card** on the Calibrate tab: wheelbase, front and rear track,
  steering ratio and the speed floor for the per-wheel slip readout, with the Audi
  TT Mk3 defaults and a reset. The values are included in backups.
- **Release publishing.** CI builds, tests, and publishes each tag to GitHub
  Releases and to the update feed on the `ota` branch, using the `> ` line under
  the version heading in this file as the release notes.
- **Settings keys** `forceModesPriority` and `boardRev` in `/api/settings`.

Carried forward from Edge v8 into the v9 base (details under each v8.00.x entry
below): the restyled dark UI with the live gauge, lock trace and connection badge;
the Expert 3D surface and curve view; Calibrate tab with the not-calibrated
banner; Launch PWM floor and per-car torque ceiling; lock engage and release ramps
in milliseconds; steering-angle lock taper; per-corner slip and drive mode over the
diagnostic channel; the learn interlock (refused above 5 km/h, previous table
restored on cancel); stale CAN inputs failing safe; CAN bus-off recovery; the
mutex around shared control state; installable PWA and full-screen toggle; the
host-runnable test suite and the release build profile.

### Changed

Differences from Edge v8 that you will notice:

- **The speed window now gates every lock path.** Disengage under speed, disengage
  above speed and minimum throttle apply to force modes (TC, hazards, external
  button) and to Expert mode. On Edge v8 those bypassed it.
- **New flash layout, one USB flash.** The Bluetooth release made the app slots
  larger (0x1C0000 each) and the web UI partition smaller (0x70000 at 0x390000).
  A partition table cannot change over the air, so a unit on Edge v8, or on an
  upstream build from before the Bluetooth release, takes v9 once over USB. A
  merged-image flash also blanks the settings area (expected from esptool's
  padding, not yet checked on a unit). The README shows how to flash the separate
  parts instead, which leaves the settings area at 0x9000 alone.
- **Settings keep their names.** The single `openhaldex` NVS namespace and its key
  names are unchanged, so Edge v8 settings are read as they were. The v8 steering
  taper (start, full, floor) is converted into upstream's five-point breakpoint
  curve, which is now the one implementation; a fresh unit starts with that curve
  on (100% to 45 deg, 80% at 90, 50% at 180, 20% at 360). A stock upstream unit is
  migrated once from its old per-key namespaces.
- **From the home network the UI asks for a login** (see above). The Update tab,
  the backup tool and `curl` need `admin` and the WiFi password there.
- **The AP password card no longer offers an open network.** Saving a new password
  restarts the access point. The long press on the mode button clears the password
  and the SSID back to the default and puts the unit into first-run setup mode.
  `/api/wifi/reset` answers 409.
- **One lock ramp.** The millisecond engage and release ramps are the mechanism.
  Upstream's `lockReleaseRatePerSec` (web and the DashCAN settings characteristic)
  maps onto the release ramp, so both front doors work.
- **Update endpoints.** The web UI image goes to `/ota/update/fs` (v8 used
  `/ota/updatefs`). The SHA-256 query on uploads is no longer used: the chip checks
  the firmware image and the filesystem is checked by mounting it. The Software
  Update card moved from Settings to the Update tab as "Update from a File".
- **Live Diagnostics replaces the UDS toggle** and covers UDS and TP2.0. It is off
  by default.
- **Default correction factor without a learn table** stays Edge's (lock + 20)/2,
  which matches the fit in the source comment (upstream computes lock/2 + 20; an
  upstream pull request lines them up). The E2E checksum DataID position follows
  upstream's, verified against a capture.
- **Learn no longer forces BPK packing.** The table is measured under the unit's own
  Fix Hunting setting. The v9 UI has no Fix Hunting switch; Long Learn tries it on
  Gen5 when the baseline is not smooth.

### Fixed

- **Update uploads no longer end the request early.** The upload callbacks used to
  answer 200 on every chunk, which closed the connection mid-upload and could crash
  the web server. The outcome is now sent once after the body (upstream engine,
  kept). A short merged file is refused before anything is erased, and a half
  written filesystem is erased so it cannot mount.
- **CAN Sleep now gates the WiFi shutdown** as well as the CPU scaling, so switching
  it off keeps the WiFi up (louij2, PR #39).
- **Gen5 VAQ** is accepted by the settings API and its frames run in normal mode
  (Forbes, V9.00.0).
- **The lock-release fix** from the Bluetooth pull request (danati, PR #44).
- **The access point hands out no gateway or DNS** (Forbes, V9.00.0), compatible
  with the phone-probe 404 above.

### Notes

- The v9 firmware is built on upstream; Edge's firmware changes are ported onto it
  rather than the other way round. `include/OpenHaldexC6_ver.h` has the V9.01.0
  block.
- Not carried over from upstream: the `Releases/` folder of Forbes binaries (Edge
  publishes through tagged releases) and the Discord workflow. Upstream's dial
  gauge customiser, steering lock-scale table editor and 3D lock map card are not
  in Edge's UI; Edge has its own steering taper and 3D expert map.
- This branch has been built and host-tested. Bench and in-car checks of the v9
  build are still to do, and a USB flash from Edge v8 has not been run on a unit.

---

## v8.00.18 - 2026-09-17

### Added

- **THIRD_PARTY_NOTICES.md** documenting the upstream lineage this fork derives
  from, including the MIT attribution for the meatro/OpenHaldex-S3 CAN analyzer /
  GVRET tooling and the ABangingDonk Gen1 origin. The README acknowledgements and
  a divergence note (what upstream items are deliberately not adopted, and why)
  were added to match.

### Fixed

- **Cancelling a Haldex learn no longer destroys the previous calibration.**
  Starting a learn wiped the table before the sweep began, so a cancel (or the
  speed interlock aborting mid-sweep) left the device with no table at all -
  silently reverting to the default CF formula and, because the BPK packing
  selector keys off table validity, potentially flipping Motor_11 from BPK back
  to V3 packing. The previous table is now snapshotted before the sweep and
  restored on cancel or abort; only a completed sweep replaces it.

- **Gen2/Gen5-0AY standalone Motor_5 rolling counter now actually rolls.** A
  copy-paste bug incremented Bremse_1's counter instead of Motor_5's, freezing
  the Motor_5 counter byte forever and pushing the Bremse_1 counter past its
  expected wrap band between frames, glitching that frame's continuity counter.
  Present in both the Gen2 and Gen5 (0AY) frame builders.

- **Gen41 heartbeat liveness now goes stale when the Haldex is unplugged.** The
  0x1CF/0x331 "alive" flags were set on frame arrival and never cleared, so the
  dashboard kept reporting the FDCM as alive after disconnection. Each flag now
  ages out off its own last-seen timestamp using the same 1 s health timeout as
  the rest of the CAN liveness logic.

- **Gen41 standalone 0x1C3 counter byte no longer clocked by dashboard
  housekeeping.** The 25 ms frame's D7 was fed from a main-loop debug counter
  whose rate depended on WiFi work, making the wire byte nondeterministic. It
  now uses a dedicated rolling counter stepped once per frame.

- **Drive mode no longer resets on reboot.** Changing the haldex generation in
  Settings wrote the generation number (1/2/4/41/50/51) into the stored drive
  mode, which is a separate 0-5 value. On the next boot that out-of-range value
  didn't match any mode and fell back to FWD, so the device forgot the mode you
  had selected. Setting the generation no longer touches the stored mode. The
  boot mapping from stored mode to runtime mode is now a host-tested
  `mode_from_last_mode()` seam with regression tests covering the generation
  values that used to corrupt it. Inherited from the upstream V8.00.2 import.

- **ESP_14 launch authority: full command now declares the full operating
  range.** The standalone Gen 5.0 CQ path fed the correction-factor-attenuated
  torque into `BR_Vorg_*_Max`, which is the operating-range ceiling, not a
  torque request - collapsing the declared range to ~60% and capping PWM below
  stock at full command. Range-max is now decoupled from the CF via a host-tested
  `esp14_range_max()` seam (byte-identical to the CAN-passthrough edit), so full
  command declares the full 0xFE range and the launch floor gains real headroom.

### In progress (not yet confirmed on-device)

- **Phone cellular-data while connected to the device.** When a phone joins the
  device's WiFi, its OS fires an internet-check probe (Android `generate_204`,
  Apple `hotspot-detect`, Windows NCSI, Firefox `canonical`). The intent is for
  the AP to answer those so the OS concludes "no internet, not a captive portal"
  and keeps its own 4G/5G alive. This build adds a catch-all DNS responder plus a
  bare-404 probe handler toward that, but on-device testing shows the phone still
  drops cellular - the fix is not yet working and the approach is under review.
  The `is_captive_probe()` probe set remains host-tested. Do not rely on this
  behaviour yet.

---

## v8.00.17 - 2026-09-17

### Added

- **Calibrate tab.** A new top-level tab (second in the nav, after Dashboard)
  that groups the per-car setup in the order it should be done: Generation,
  Learn Haldex, Lock calibration, and the Launch PWM floor. Each control has a
  short inline description plus a tappable (i) button that opens a plain-language
  explanation, aimed at users who plug the module in without reading a manual.
  These controls moved out of the Settings "Haldex Calibration" card; Settings
  keeps triggers, controller options, low-power, and updates.
- **Not-calibrated warning (soft gate).** When no learn table exists, the
  Dashboard shows a dismissible banner explaining that lock is running on an
  estimated factor and usually drives worse than Stock until a Learn is run, with
  a shortcut to the Calibrate tab. The Calibrate tab shows a matching
  calibrated/not-calibrated status chip. Nothing is disabled - competent users
  (restored table, bench, deliberate stock passthrough) are not blocked. Driven
  off the `tableValid` flag already returned by `/api/learn/status`; front-end
  only, no firmware change.
- **Launch PWM floor (experimental).** A tunable slider (0-100%, defaults to 0 =
  unchanged) that raises the ESP_14 `BR_Vorg_*_Min` bytes the Haldex sees while
  lock is commanded. Upstream pinned these `Min` bytes at 0, letting the Haldex
  settle to its own minimum clutch PWM; raising the floor forces it to hold
  higher under load. The floor is routed through the same lock-target gating as
  the `Max` bytes, so it collapses to 0 off-throttle, in FWD, and while coasting
  (no always-engaged effect), and is clamped strictly below `Max` so the Haldex
  keeps modulation headroom. Applied on both the CAN-passthrough and standalone
  frame paths.

### Changed

- **Fix Hunting toggle removed from the web UI.** The learn already forces the
  DBC-correct BPK Motor_11 packing for its own duration and afterward whenever a
  valid learn table is present, so the manual toggle was only ever needed for a
  bare 554K controller at partial lock with no learn table. The BPK packing path
  and the `fixHunting` persistence field are unchanged internally (EEPROM layout
  is stable); only the confusing manual control is gone.

### Fixed

- **Stuck-at-100% lock on partially-learned tables.** When more lock was
  requested than the learn sweep ever measured, the learn-table lookup returned
  a hardcoded correction factor of 100. That made the firmware command the full
  frame value (full `bpkCeilingNm`) for a lock target the car never actually
  learned - the stuck-at-100% field symptom on a light-load or interrupted
  learn. The lookup now clamps to the correction factor of the highest learned
  engagement (argmax), so it never extrapolates past learned data. An all-zero
  table safely yields zero. Added regression tests covering in-range targets,
  partial sweeps, plateau tables, and the degenerate all-zero case.

### Fixed

- **Loss of drive from a stalled CAN controller no longer needs a physical
  replug.** Both CAN receive tasks (chassis and Haldex) waited on the frame
  queue with an infinite timeout. If a controller stopped delivering while the
  module was awake - a bus-off event, or the TWAI power domain coming back
  stopped after a light-sleep cycle - the receive call never returned, so the
  existing recovery code never ran. The task parked on a dead controller, the
  Haldex lost its frame feed, and the module sat dead until power was pulled.
  The receives are now bounded (250 ms), and a stalled controller is detected
  and recovered: a stopped controller is restarted, a bus-off one is sent into
  recovery, and if the drive-critical chassis bus stays unrecoverable for ~3 s
  the module cleanly restarts to restore drive. A running-but-quiet bus (normal
  gaps between frames) is treated as healthy and never escalates.
- **Automatic light sleep disabled to stop the CAN domain being powered down
  mid-drive.** On the ESP32-C6 there is no armed GPIO wake source for automatic
  light sleep, and entering it power-gated the TWAI domain, which could come
  back stopped with nothing to wake it. Light sleep is now off and the TWAI
  power domain is held up at all times; the low-power feature still saves power
  by shutting down WiFi and the LED (and parking the transceivers in aggressive
  mode) while the CPU keeps running, so the receive task, frame counter and wake
  ISR stay live and the module can always recover on its own. CPU frequency
  scaling for idle savings is unchanged.
- **Control-path deadlock backstop.** The low-power supervisor task now feeds
  the hardware task watchdog on every iteration, so if the shared state mutex is
  ever lost and the control path deadlocks, the watchdog reboots the module
  instead of leaving it hung.

## v8.00.16 - 2026-07-18

First tagged release of this fork. Everything below is the delta over Forbes
Automotive's OpenHaldex-C6 V8.00.2 base, shipped as a single merged flashable
image (`openhaldex-c6-v8.00.16-merged.bin`).

### Security

- **Committed OTA password removed.** V8.00.2 carries a hardcoded `OTA_PASSWORD`
  literal in source and prints it to the serial log. This fork removes it. There
  is no compiled-in credential and no build step to set one: on first power-up the
  device redirects to a `/setup` page where you set your own WiFi AP password
  (WPA2, 8-63 characters), stored to NVS. It is rotatable later from the WiFi
  Access Point card on the Diagnostics tab (`POST /api/wifi`).
- **The WiFi AP password is the single auth boundary.** There is no per-endpoint
  HTTP login. The mode, settings, tune and learn endpoints, plus host-to-device
  CAN injection on the analyzer port, are reachable by anyone associated with the
  AP - the same transport model as V8.00.2. What changed is that the committed
  password is gone, so the AP itself is the gate: until you set a WPA2 password
  the AP stays open only to reach `/setup`, and while it is open the dashboard and
  every other route redirect to setup and analyzer-port CAN injection is refused
  outright. Once the password is set the AP restarts secured, and joining it is
  the boundary for the UI, the endpoints and OTA flashing alike. Passive analyzer
  sniffing is receive-only and transmits nothing to the bus.
- **HTTP body buffer allocation corrected.** The request body buffer was
  allocated with `new String()` but ESPAsyncWebServer frees `_tempObject` with
  `free()`, which is undefined behaviour on a mid-body abort. It is now a
  `malloc`-owned buffer matched to the `free()` call, with the sentinel restored
  so trailing chunks of a rejected body no-op.

### Firmware correctness

- **Stock mode no longer mirrors engagement back as the lock command.** The
  lock-target calculation returned the Haldex's own reported engagement as the
  commanded target for Stock mode (both the base mode and a force-mode trigger
  configured to Stock). Whenever that value was packed into transmitted frames
  (standalone always; inline while editing), engagement 100% commanded 100%,
  closing a positive feedback loop that latched the clutch at full lock until
  FWD was selected or the unit power-cycled. Stock now commands zero forced
  lock, and the inline gateway detects "effective mode is Stock" (base mode or
  forced value) and forwards chassis frames untouched - true passthrough
  instead of frame edits built from mirrored engagement. The brake/handbrake
  follow override is skipped under the same condition, so effective Stock is
  a genuine passthrough even with a follow override enabled.
- **Standalone CAN frames no longer transmit uninitialized flag bits.** Around
  40 frame builders declared the outgoing `twai_message_t` on the stack and set
  only the identifier, length and data, leaving the flags word (extended-ID,
  remote-request, single-shot, self-reception) as stack garbage. A stray RTR or
  extended-ID bit would silently corrupt the keep-alive frames the Haldex
  depends on. Every local frame is now zero-initialized at declaration.
- **Debug printf calls no longer compile into release builds.** The `DEBUG()`
  macros were gated with `#ifdef enableDebug`, but `enableDebug` is always
  defined (as 0 or 1), so the live `Serial.printf` variant was selected even in
  the release build - per-second status prints on a serial port that release
  never opens, with every format string baked into flash. The gate is now
  `#if enableDebug`, restoring the intended release behaviour.
- **UDS::sendRequest capacity bug fixed.** The function zeroed the in/out
  `responseLen` before it was used as the copy bound, collapsing every bound to
  zero so every `readDataByIdentifier` returned zero bytes. Capacity is now
  captured before it is zeroed, so the built-in ECU read returns real data.
- **Haldex fin/clutch temp raw words exposed for calibration.** The 16-bit temp
  DIDs (`0x2BE4` cooling fin, `0x2BF1` clutch) are decoded with a
  `(rawLE - 22767) / 100` scale disassembled from the upstream binary that has
  never been checked against a known temperature. The decoded reading still
  displays, and the raw 16-bit wire words are now also exposed in the `/api` JSON
  (`coolingFinTempRaw`, `clutchTempRaw`) so the true offset and scale can be
  solved against live VCDS values once captured. The current scale is left in
  place until real data replaces it - no second guess is stamped over it.
- **ESP_10 (0x116) E2E checksum DataID corrected.** The `ID_SEQ_116` array was
  all `0x05`, a verbatim copy of the EPB_01/0x104 table, so the live pass-through
  and standalone generator both produced a wrong checksum for the ESP_10 frame.
  The correct VW MQB E2E DataID `0xac` is now used. Bench validation against a
  real Gen5 unit is still pending.
- **CAN bus-off recovery automated.** In V8.00.2 the bus-health alert read only
  ran inside an `if (detailedDebugCAN)` block, used the legacy single-bus
  `twai_read_alerts`, and had no recovery path, so a bus-off event left the
  controller stopped until power-cycle. It is now an always-on dual-bus
  `twai_read_alerts_v2` per handle, `twai_start_v2` is called on the recovered
  bus, and per-bus failure state is tracked so a single-bus recovery never clears
  the latch while the other bus is still stopped.
- **Uploaded lock-table rows validated against the speed axis.** The tune-upload
  handler checked each lock-table row length against the throttle axis count when
  the row is indexed by the speed axis. Masked today because both are 7, but a
  malformed row would slip through if the grid dimensions ever diverged.
- **Received engagement percentage clamped instead of extrapolated.** The CAN
  parser scaled the raw Haldex engagement byte with Arduino `map()`, which
  extrapolates outside its input window. A raw byte below the low bound produced a
  negative percentage that wrapped when stored in the `uint8_t` engagement global
  (e.g. -1 became 255), and a byte above the high bound exceeded 100. The scaling
  now clamps into the window first, so every generation's decoded engagement stays
  0-100; in-window frames are byte-identical to before.
- **Speed-disengage gate corrected.** The passive-mode speed gate read
  `(under==0) || (speed<=under) || (speed>=above)`, which was always true because
  the upper bound defaults to 0 (so `speed>=0` always held) and which disengaged
  lock in the wrong band. Lock is now permitted only while the vehicle speed is at
  or above the lower cut AND at or below the upper cut, with either bound of 0
  disabling that side.
- **Learn-table over-request clamps to the highest learned engagement.** When a
  requested lock target exceeded every value in the learn table, the correction-
  factor search fell through with a factor of 0 and delivered zero lock exactly
  when maximum lock was wanted. It now clamps to the highest learned engagement
  instead.
- **Non-monotonic tune axes rejected on upload.** The expert-map interpolation
  assumes strictly-ascending speed and throttle axes; an out-of-order axis
  silently mis-interpolated. The tune-upload handler now rejects a tune whose
  speed or throttle axis is not strictly ascending.
- **No-learn-table fallback correction factor corrected.** Without a valid learn
  table the Gen5 fallback scaled the requested lock with `(target / 2) + 20`,
  which over-delivered (a 40% request produced a ~40% correction factor instead
  of 30%). The formula now matches its own comment and the Gen4.1 branch,
  `(target + 20) / 2`, so a device with no learn data tracks the request instead
  of running high. Devices with a valid learn table were never on this path.
- **Learn sampling hardened against duty-loop overshoot.** Near lock-up the
  Haldex ECU briefly commands full PWM (an audible pump oscillation above ~60%
  engagement), so a single engagement read at the end of a learn step could
  decode to a clean 100 and, written verbatim, poison the learn table. Each
  correction-factor step now samples engagement across a short window and takes a
  median with a monotonic clamp against the previous step, rejecting a lone spike
  or CAN dropout without changing total learn duration.
- **Web UI restored after a failed filesystem OTA.** Both filesystem update
  paths (the merged image and a direct littlefs.bin upload) unmount LittleFS
  before overwriting the partition, but every failure branch returned an HTTP
  error and left it unmounted, killing the web UI until a power cycle. Every
  failure path now attempts a remount (best effort - a partially-written
  partition may not mount, but the HTTP API and a retry upload keep working
  either way), and a failed littlefs.bin upload revokes its chunk
  authorization so trailing chunks stop writing to the partition. Concurrent
  uploads are rejected (409) while one is in progress, and a client that
  vanishes mid-transfer triggers a disconnect cleanup that aborts the open
  OTA handle, remounts the filesystem, and releases the in-progress flag -
  previously a torn upload left all of that latched until a power cycle.
- **UDS read endpoint validates the request CAN ID.** `/api/uds/read` rejected
  a malformed response ID but let a malformed request ID parse to 0 and
  transmit the UDS request on CAN ID 0x0. Both IDs are now validated.
- **CAN transmit failures are counted instead of ignored.** Every gateway-path
  transmit ignored its return value, so a send that failed at the call site
  (TX queue full, driver stopped) vanished without a trace. Sends now go
  through a wrapper that counts failures per bus and logs the first and every
  256th in debug builds; driver-level TX errors were already surfaced via bus
  alerts.

### Safety interlocks and fail-safes

- **Learn sweep speed interlock.** The learn sweep ramps the clutch to full
  lock over ~30 seconds and could previously be started (and would keep
  running) at any road speed. Starting is now refused above 5 km/h, and a
  running sweep aborts itself if the car moves off, without publishing the
  partial table. The web UI reports why.
- **Stale CAN inputs now fail safe.** Speed, throttle, the ESP/hazard
  force-mode flags, ABS validity and reported engagement were only ever
  overwritten by frame arrival, so on chassis or Haldex bus loss they latched
  their last value indefinitely - in standalone that meant synthesizing lock
  from stale data forever, including a stale force-mode flag holding a forced
  mode on. Once the existing 1-second CAN health timeout declares a bus dead,
  those inputs are zeroed; zero speed/throttle fails the lock-enable gates, so
  the commanded lock decays to open.
- **`/api/uds/read` no longer steals frames from the CAN gateway.** The
  diagnostic read helper called `twai_receive` directly from the web handler -
  a second consumer racing the gateway parse task for every bus-0 frame, with
  each frame it won consumed and never forwarded, while blocking the web
  server task for up to 2 seconds. Responses are now tapped (copied) out of
  the normal parse path into a dedicated queue, the gateway keeps every frame,
  concurrent reads are rejected, and the wait is bounded at 300 ms.
- **CAN driver queues resized from seconds of backlog to ~30 ms.** The TWAI
  queues were 2048 RX / 1024 TX per bus (~140 KB of heap) - deep enough that a
  stalled parse task would later replay several seconds of stale chassis
  frames to the Haldex instead of dropping them. Now 128 RX / 64 TX; real
  overruns surface through the existing RX_QUEUE_FULL alert monitoring.
- **Speed byte in the OpenHaldex CAN broadcast clamps instead of wrapping.**
  The 0x6B0 status broadcast truncated the 16-bit vehicle speed to its low
  byte, so 256 km/h read as 0 to any consumer (gauge, external display). It
  now clamps at 255.
- **Every API POST path now answers.** The mode handler never sent an HTTP
  response at all, and the settings/tune handlers returned silently on invalid
  input, leaving the client hanging until TCP timeout - visible as random UI
  freezes on a weak AP link. All paths now return explicit success or a 4xx
  with an error message, and the UI shows a toast instead of silently
  snapping the mode highlight back.

### Web UI safety and accessibility

- **Destructive actions confirm first.** Clear Learn Data (which destroys a
  calibration that takes a full sweep to rebuild, and sits directly under the
  Learn/Cancel buttons) and Restore Defaults (adjacent to Apply) both asked no
  questions; each now requires a confirmation, and Clear Learn Data is styled
  as a danger button.
- **Settings toggles are reachable by keyboard and screen reader.** The
  toggle checkboxes were `display:none`, removing every settings switch -
  including Disable Controller - from the tab order and the accessibility
  tree. They now use the visually-hidden pattern with a visible focus ring,
  and the touch target meets the 44px minimum.
- **Service worker never caches `/ota/`.** The updater polls `/ota/health` to
  detect the post-flash reboot; a cached response would report the module up
  while it was still flashing. `/ota/*` now always goes to the network, like
  `/api/*`.

### Concurrency and persistence

- **Shared control state guarded with a mutex.** Cross-task globals (drive state,
  lock target, and the tables the standalone generators read) were unguarded. A
  single non-recursive `stateMutex` is created before any task spawns and the
  read/write sites are guarded, so the CAN hot paths can't read a half-updated
  value.
- **Settings consolidated onto one NVS namespace.** `readEEP` called
  `pref.begin()` with a setting name as the namespace per call, so only the
  last-opened namespace persisted and first-run seeding never ran. It is
  consolidated onto a single `openhaldex` namespace with a first-run seeded
  sentinel and a one-time migration from the prior de-facto namespace.

### Changed

- **Lock response tuning re-united from %/s to milliseconds.** The attack and
  release sliders were percent-per-second, so a "5 second decay" was buried in an
  awkward unit (5 %/s) and fine control was impossible - near the fast end even a
  10 ms change needed thousands of %/s of slider resolution. They are now
  milliseconds for a full 0-100% travel, `0-1000 ms` in clean 10 ms steps, and
  `0 = instant` in each direction. Making release instant also removes a footgun:
  under the old unit a release rate of 0 meant "never releases" (clutch stuck
  locked), which is why release was floored at a nonzero rate; in milliseconds 0
  cleanly means "snap open." Persisted `%/s` settings on existing devices are
  migrated once to the equivalent time (old 120 %/s release default becomes
  833 ms) and re-saved under the new keys.
- **Dashboard layout consolidation.** The five tabs were 21 stacked single-topic
  cards; related controls are now grouped into 13, cutting vertical scrolling
  by roughly 40% with no signal removed. The Haldex state readout folds into the
  glance card footer; the Lock Response trace sits as its own card directly below
  the glance tiles so the temps/speed/throttle tiles stay top-of-screen on a
  phone; the three lock-disable cutoffs (under-speed, above-speed, min-throttle) become
  one "Lock Disable Conditions" card with a per-row icon and a live hint that
  warns when the two speed cutoffs overlap into a dead band; the CAN status,
  signals and brake/handbrake cards merge into one "CAN" card; the two WiFi
  cards into one "WiFi Access Point"; and the Settings tab folds the generation
  selector into the Learn card and the output toggles into "Inputs & Triggers".
  DOM ids are unchanged, so load/save and the API payloads are untouched.
- **Dashboard hero relabelled "Target duty" -> "Target lock".** The big hero
  number reads `lockTarget`, which the firmware derives from the drive mode (50:50
  requests 100, 60:40 requests 40, and so on) - it is the lock percentage the unit
  is requesting, not a coil duty cycle. The old "Target duty" label wrongly implied
  it was the solenoid PWM the Haldex module applies, which is a separate quantity
  the module chooses itself. The label now matches what the value actually is.
- **Dashboard poll rate no longer pinned to 1Hz.** The live poll used a fixed
  500ms `setInterval` with a one-in-flight guard; when a response landed just after
  a tick had already fired and bailed, the next tick was a full interval away,
  collapsing the effective rate from a nominal 2Hz to about 1Hz. The poll is now a
  self-scheduling loop that fires the next request as soon as the previous one
  settles (150ms floor), so the update rate tracks the device's real response
  latency instead of being quantised to a fixed tick. A generation token stops the
  loop while the page is hidden so backgrounding can't leave two loops running.

### Fixed

- **Haldex temperatures could read a fake 0 before the first sample.** The UDS
  clutch and cooling-fin temperatures (decoded and raw) are zero until the module
  first answers, and were published to `/api` as `0` - indistinguishable from a
  real 0 degC reading, which corrupted the raw-byte capture used to solve the
  temperature scale. Each field now publishes as `null` until its DID has been
  decoded at least once in the session, and reverts to `null` when the session
  ends.
- **A learned lock table could be applied to the wrong CAN frame.** A learning run
  always runs under the DBC-correct BPK packing, so the table it builds is calibrated
  against BPK frames. But when driving with Fix Hunting off the firmware sent the
  legacy V3 frame while still applying that BPK-measured table - a mismatch that
  made lock behave differently than it did during the Learn (worst case, stuck at
  full lock). The frame selector now stays on BPK whenever a valid learn table
  exists, regardless of the Fix Hunting switch, so what you calibrated is what you
  drive. Users who have never done a learning run are unaffected and keep the V3 default.
  The standalone CAN path now shares the same selector, so it can no longer drift
  from the passthrough path.
- **Map slots read "Empty slot" on Load, and you couldn't choose which slot to
  save into.** Two problems in the on-device tune slots. First, the saved-tune
  list and the Load action decided "is this slot used?" with two different NVS
  calls - the list checked the stored blob's reported length, Load actually read
  the blob back - and those two calls can disagree, so a slot that loads fine
  could still be listed as empty (and vice versa). The list now reads the blob
  the exact same way Load does, so the two can never disagree. Second, empty
  slots were greyed out in the dropdown, so there was no way to pick a specific
  slot to save into - "Save As" just took the first free one. Empty slots are now
  selectable and each option shows its slot number, so you can save straight to a
  chosen slot (and re-save reclaims any slot that had been left unreadable).
- **Accidental toggle/slider changes while scrolling.** On the phone a finger that
  landed on a slider while flicking the page would drag the value, and a scroll
  that started or ended on a toggle would flip the switch - so Standalone, Disable
  Controller and the sliders changed by accident. Sliders now let a vertical scroll
  pass straight through (only a deliberate sideways drag moves them), and a toggle
  ignores a "tap" whose finger actually moved (a scroll, not a press). Sliders also
  no longer jump their value when you tap the bar - the value only changes when you
  grab the thumb and drag it, so a stray press on the track can't slam a setting to
  wherever your finger landed.
- **Disable Controller, Standalone and Analyzer now confirm before switching on.**
  These three take the unit out of active control, so switching one into its
  disruptive state now asks first - a stray tap can't silently disable the
  controller, go standalone, or enter analyzer mode. Turning them back off is
  unchanged.
- **Drive-mode selection no longer snaps back to the old mode.** The dashboard
  re-applies the device's reported mode every poll so external changes show up, but
  a poll already in flight when you picked a new mode would report the old mode and
  revert the highlight. The UI now holds your selection until the device confirms
  the new mode (or a short timeout), so the pick sticks.
- **Expert multi-select: first tap after a long-press is no longer eaten.** The
  long-press that enters multi-select armed a "swallow the next click" guard to
  absorb the ghost click a touch normally trails. But a long hold makes the
  browser fire `contextmenu` instead of `click`, so the ghost never came and the
  guard stayed armed, eating the user's next deliberate cell tap (the reported
  "first box doesn't highlight" bug). The guard is now armed with a short expiry,
  so a tap arriving after the ghost window registers normally.

### Added

- **Live diagnostics step aside for an external scan tool.** When a real scanner
  (VCDS, ODIS or a generic OBD tool) starts addressing the chassis bus, the
  device auto-pauses its own MQB UDS polling so the two don't fight over the
  diagnostic session, then resumes on its own once the tool goes quiet for four
  seconds. Detection watches Bus 0 for the reserved ISO/VAG tester request ids
  (`0x7DF` OBD functional, and the `0x700`-`0x71F` physical-tester range); our
  own polling transmits on Bus 1, so any of those seen inbound is a foreign tool.
  The live-data API exposes `diagToolActive` so the UI can show why the readout
  paused. The match and the timeout window are host-tested pure predicates
  (`is_external_diag_request_id`, `external_diag_active`). Forbes independently
  added the same coexistence in upstream V8.00.3; this is the equivalent on the
  V8.00.2 base with the decision logic pinned by the native test suite.

- **Software Update card with single-file OTA.** The Settings tab now has a
  Software Update section: current firmware version/build/slot, the live
  safe-state gate with its blocking reason, and one upload-with-progress slot.
  It takes the release's single merged image - the same file used for USB
  flashing - and updates firmware and web UI in one upload, so an end user
  handles exactly one file. `POST /ota/update` classifies the upload from its
  first bytes: a merged image is split by flash offset (app segment to the
  spare OTA slot, filesystem segment to the LittleFS partition; the
  bootloader, partition table and NVS regions are skipped, so settings and the
  learn table survive), while a bare `firmware.bin` or `littlefs.bin` still
  works for partial updates (`POST /ota/updatefs` remains as the explicit
  filesystem endpoint). The firmware path keeps the dual-slot OTA semantics
  (write to spare slot, reboot, auto-rollback on failed safety checks), and
  everything sits behind the same safe-state gate. Wrong-file guards check
  real image magics: filesystem writes require the littlefs superblock magic,
  and an ESP image too big for the app slot but too short to be a merged image
  is rejected as truncated. The classification and merged-image chunk routing
  live in a host-tested pure header (`OpenHaldexC6_OTARoute.h`). Previously
  the OTA endpoints existed but nothing in the UI linked to them - updating
  meant knowing to type `/update` into the address bar, and the web UI itself
  could not be updated over the air at all.

- **Installable PWA.** The web UI can be added to a phone home screen and
  launched full-screen with one tap: web app manifest, generated icon set
  (including maskable and Apple touch icons), and a service worker. The service
  worker never caches `/api/*` or POSTs - live telemetry and control always hit
  the device - and serves the HTML/CSS/JS shell network-first so a UI update is
  picked up the moment the module is reachable, with the cached shell as a
  fallback when it briefly is not. iOS Safari gets full standalone from the
  Apple meta tags alone; Android Chrome may open as a browser tab over plain
  http (secure-context rule), where Samsung Internet is more lenient.

- **Full-screen toggle in the header.** One tap hides the browser chrome using
  the Fullscreen API, which - unlike PWA install - works over plain http, so an
  unmodified phone gets the full-screen dashboard without any flags or install
  step. The button hides itself where the API doesn't exist (iPhone Safari).
  The manifest also declares `display_override: fullscreen`, so when the app
  is installed from a secure context, supported browsers open it full-screen.

- **Plain-English help across the tuning UI.** The drive-mode drawer now
  describes what each mode actually does (Stock passes the factory engagement
  through, FWD holds the rear open, 50:50/60:40/75:25 hold progressively lighter
  fixed lock targets, Expert follows the throttle/speed map) instead of showing
  bare labels. Added inline hints to the previously unexplained controls: Haldex
  Generation, the brake/handbrake follow/invert outputs, and the Controller and
  Connectivity toggles (Controller Disabled, Standalone Mode, Use CAN if
  Available, Broadcast over CAN). Copy only - no behaviour change.

- **Per-corner slip and drive-mode over the diagnostic channel.** OpenHaldex now
  answers three supplier-specific UDS DIDs on the Haldex address (0x70F request ->
  0x779 response), the same channel that already carries clutch temps/PWM, because
  the car's gateway does not forward the passive 0x6B0/0x6A0 broadcasts to the OBD
  port. `0xFDA0` (lock) returns commanded lock %, applied engagement, and the live
  drive mode. `0xFDA1` (slip) returns geometry-compensated per-corner slip - each
  wheel's actual speed against the speed Ackermann geometry predicts for its turn
  radius at the current steering angle, so a straight launch and a mid-corner
  break-loose both read true slip rather than steering geometry, in [FL,FR,RL,RR]
  order. `0xFDA2` (mode) is a WriteDataByIdentifier target: a one-byte mode write
  sets `state.mode` (validated, mutex-guarded) and replies positive, so a UDS
  tester such as the Rokketek gauge can set the drive mode and confirm it by
  reading `0xFDA0` back. The four corner-slip values are also exposed as
  `cornerSlip` on the web dashboard JSON. TT Mk3 geometry constants are
  compile-time and flagged for on-car calibration. Not present in V8.00.2.

- **Learn Haldex calibration chart.** When a learned calibration table exists the
  Learn section now plots it as a curve - commanded correction factor on X,
  measured Haldex engagement on Y - against a dashed 1:1 reference, so where the
  Haldex over- or under-responds reads at a glance. It renders on page load and
  after a learn completes, and clears when the table is cleared. Render-only from
  the table `/api/learn/status` already returns; no firmware change, no extra
  device load.

- **Steering-gain reduction (off by default).** Scales the lock target down as
  steering angle increases, so the rear axle is not fighting the front through
  tight corners and car parks. The angle is decoded from the MQB LWI_01 (0x086)
  frame; gain stays 100% up to a configurable start angle, ramps linearly to a
  configurable minimum by the full angle, and the reduction is bypassed whenever
  the steering signal is stale or flagged degraded (fails toward stock
  behaviour). Toggle and sliders live in the web UI; the live signed angle and
  applied gain show on the Diagnostics page so the decode can be verified on the
  car before enabling. Not present in V8.00.2.
- **Lock engage rate, and the dead rate-limit settings wired up.** V8.00.2
  rate-limits only the release direction, and its lock-release rate slider and
  enable toggle were POSTed by the web UI but never read by `/api/settings`, so
  they did nothing. This fork accepts and persists both, adds a lock-engage rate
  so rising transitions can be slewed too (0 keeps the instant default), and
  shares one step function between both directions.
- **Web UI restyle and mobile pass.** A dark dashboard theme, a semi-circular
  engagement arc gauge with a target tick, polling that pauses while the page is
  hidden, and general touch and reduced-motion polish. Client-side hardening:
  overlapping status polls are guarded and time-bounded, missing DOM nodes are
  handled, and failed settings fetches no longer throw.
- **Expert tune-map curve view.** The Expert editor now draws the lock surface
  as a line chart below the grid, so the 7x7 table of numbers reads as curves
  while you tune. Two views toggle between lock-vs-speed (one line per throttle
  band) and lock-vs-throttle (one line per speed band), with a colour ramp and
  legend for the bands. It is read-only and redraws as cells or axis values
  change; it does not alter what is written to the Haldex.
- **Connection-status badge.** The header now shows a live/reconnecting/offline
  badge driven by the dashboard poll. A dropped access-point link used to leave
  the last gauge values frozen on screen looking current; the badge flips to
  "Reconnecting…" after the first missed poll and "Offline" after three, so
  stale numbers can't be mistaken for live data while driving. Recovers to
  "Live" on the next good poll.
- **Live lock-response trace.** The dashboard now plots a rolling 15-second
  strip chart of lock target vs actual engagement beneath the gauge. Where the
  gauge shows the instant pair, the trace shows how the actual chased the target
  over time, so coupling lag and the effect of the attack/release rate limits
  read at a glance while tuning. It is fed from the same dashboard poll (no extra
  device load), and the trace clears on a dropped link so a reconnect never
  bridges the outage. Target and actual drop out independently: the dashed target
  line breaks only where no CAN target is present, and a missing engagement
  reading breaks the actual line rather than plotting a phantom drop to zero or
  taking the target's line down with it.

- **On-device saved tune slots.** Five named map slots now persist in device
  NVS with list/get/save/delete endpoints, so a tune saved from one phone is
  visible from any phone. The slot library uses its own NVS namespace and never
  touches the settings handle. Replaces the earlier phone-side file
  export/import.
- **Gen5 BPK lock calibration is now a per-car setting.** The "Fix Hunting"
  (BPK) Motor_11 packing baked in one fixed calibration value for the 100%-lock
  point, so a car whose Haldex under- or over-responded to the commanded lock
  had no way to correct it. It is now an adjustable "Lock calibration" on the
  Settings page (range 100-500, default unchanged so existing behaviour is
  preserved). It is a calibration constant, not a strength dial: there is one
  correct value per car, found by running a Learn and adjusting until commanded
  lock matches delivered lock (the Sent vs Returned trace on the 1:1 diagonal) -
  higher does not lock harder. The underlying packing math was widened past its
  old 8-bit cap to the full MQB signal range, and the standalone and
  CAN-passthrough copies of the Motor_11 packing were de-duplicated into one
  host-tested function so the two paths can no longer drift.
- **Dashboard wakes for a USB host on the bench.** A USB host on the USB
  Serial/JTAG port now keeps the AP up and wakes a sleeping device, so the
  dashboard is reachable on the bench without a CAN source. Vehicle-powered
  operation has no USB host, so in-car low-power behaviour is unchanged.

### Build and test

- **Host-runnable native test suite added.** A PlatformIO `[env:native]`
  environment with Unity characterization tests pins the pure-function core:
  CRC8/AUTOSAR checksum, expert-map interpolation, lock-response rate limiting,
  steering-gain reduction, and the low-power fps-threshold wake decision. The
  wake decision was extracted into a pure `lpCanActive` seam so the firmware and
  the native test share one source of truth. Run with `pio test -e native`.
- **Release build profile added.** A separate `esp32c6-release` environment that
  forces all debug output off.
- **Board definition added.** The `esp32-c6-mini-1-n4` board file the build
  requires, which the upstream source drop did not include.
- **CI now packages a flashable binary.** The `firmware-build` job builds the
  LittleFS web-UI image and merges the bootloader, partition table, firmware and
  filesystem into one `firmware-merged.bin` (flash at `0x0`) via
  `scripts/merge_firmware.py`, which resolves the flash offsets from the built
  partition table. Every run uploads the individual binaries plus the merged
  image and `SHA256SUMS.txt` as artifacts. A tag push (`v*`) publishes a merged
  flash-from-scratch image and per-partition binaries to a GitHub Release. The
  release job holds `contents: write` scoped to itself; the rest of CI stays
  read-only.
