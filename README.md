<p align="center">
  <a href="https://forbes-automotive.com/?utm_source=github&utm_medium=readme&utm_campaign=openhaldex" target="_blank">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="/Images/FA-logo-white.png">
      <source media="(prefers-color-scheme: light)" srcset="/Images/FA-logo.png">
      <img src="/Images/FA-logo.png" width="250" alt="Forbes Automotive">
    </picture>
  </a>
</p>

# OpenHaldex Edge

> [!IMPORTANT]
> **OpenHaldex Edge is a fork of [Forbes Automotive OpenHaldex-C6](https://github.com/Forbes-Automotive/OpenHaldex-C6).** Forbes did the hard work: the reverse engineering, the Gen2, Gen4 and Gen5 logic, the work on the non-VW units, the hardware and the open-source release. Edge starts from their V11.00.18 firmware and adds to it. Same hardware, same wiring, same modes.
>
> Edge uses the **same MIT licence** as upstream, with nothing added to it. There are no plans to restrict it, now or later. Edge's own code is contributed under the same terms. See [Licensing](#licensing).
>
> For assembled modules, official firmware and support, go to [forbes-automotive.com](https://forbes-automotive.com/). Edge is a personal project, not affiliated with or endorsed by Forbes Automotive. Credit for the platform is in [Acknowledgements](#acknowledgements); what Edge adds is in [What Edge adds](#what-edge-adds) and the [CHANGELOG](CHANGELOG.md).

<p align="center">

![Platform](https://img.shields.io/badge/platform-ESP32--C6-blue)
![Hardware](https://img.shields.io/badge/hardware-Haldex%20Gen1%20%7C%20Gen2%20%7C%20Gen3%20%7C%20Gen4%20%7C%20Gen5-green)
![Last commit](https://img.shields.io/github/last-commit/Kile-Thomson/OpenHaldex-Edge)
[![Installation Manual](https://img.shields.io/badge/Installation%20Manual-PDF-blue?style=for-the-badge)](docs/OpenHaldex-C6-Installation-Manual.pdf)

</p>

OpenHaldex is an open-source **Haldex AWD controller** for Volkswagen and Audi Group vehicles with Haldex Generation 1, 2, 4 (PQ chassis) and 5 (MQB) differentials. It also drives GM, Ford Kuga and Land Rover units, and has early support for Volvo and SAAB.

The firmware runs on an **ESP32-C6**. It sits between the car and the Haldex, reads the CAN bus, and changes or generates the Haldex's commands so the differential locks the way you configured. It can work from the car's own CAN signals, or in Standalone mode for conversions with no chassis bus.

Edge takes Forbes's platform and puts day-to-day use first. The whole controller is set up from a phone: a dark web UI served by the module itself, a live engagement gauge and lock trace, a 3D expert map, per-car calibration, backup and restore, and updates straight from GitHub.

**Installation & Assembly Manual:** [read it on GitHub](docs/INSTALLATION.md) or [download the print-ready PDF](docs/OpenHaldex-C6-Installation-Manual.pdf). Forbes wrote it for their controller: the plug pinout, making up the MX23A plug, the Y-branch wiring and first setup. The web UI pages it shows are Forbes's; Edge's UI looks different.

![OpenHaldex Edge web UI: dashboard, expert 3D map, Long Learn, basic modes, home WiFi and Bluetooth, and update from GitHub](/Images/openHaldexUI.png)

*The Edge web UI, served by the module over its own WiFi access point. No app to install; open a browser on your phone. These screenshots come from the UI running against a simulator, so the numbers are made up and the layout is real.*

## What Edge adds

Everything below runs on the Forbes hardware.

**From Forbes Automotive (V11.00.18, all included):**

- Gen1, Gen2, Gen4 (PQ and GM) and Gen5 (MQB 0CQ, 0AY, VAQ) control, plus the Volvo, SAAB, Ford Kuga and Land Rover units. Standalone mode, and Expert mode with the speed/throttle table and PT cells.
- The V11 lock path, traced from each Haldex unit's own code, and one rule for frame blocks in OEM and Standalone mode.
- Learn Haldex, Long Learn and per-generation CAN frame blocks.
- Live diagnostics and fault code read and clear over UDS, KWP2000 over TP2.0, Ford KWP2000 and Volvo D2.
- Force modes from TC, hazards, the external button and the MQB drive mode select. Follow Brake, Follow Handbrake and Follow ABS.
- Haldex warnings on the dashboard, engine temperatures, a CAN test and a bench self-test.
- CAN sniffing for SavvyCAN and `tools/can_capture.py`, and low power sleep.
- Home WiFi (bridge mode), Backup & Restore and Bench Mode, contributed by louij2 (PR #39), who also contributed the lock gate reasons, the CAN broadcast and OTA fixes, the gzipped web UI and the capture tool as Luca C.
- Bluetooth LE for the DashCAN app, contributed by danati (PR #44).
- Live state, signed commands and a CAN frame relay over ESP-NOW for can2gauge gauges, and the sleep auto-setup.
- OTA updates with rollback protection, plus the release channels from PR #43.
- The PCB, enclosure and BOM files and the Installation & Assembly Manual.
- The build toolchain (Arduino 3.3.12 on IDF 5.5.5) with Espressif's libraries rebuilt smaller.

**Added by Edge:**

- A restyled web UI: dashboard with engagement gauge, live lock trace and connection badge, drive-mode drawer, 3D expert map, tune slots saved on the module, Calibrate tab, installable as a phone app.
- A web-access rule for the home network: a browser reaching the module through your router signs in with the WiFi password. See [Home WiFi](#home-wifi-bridge-mode).
- A forced WiFi password on first power-up, and no CAN injection from the analyzer port until it is set.
- Updating from one file: the release's merged image updates firmware and web UI together.
- Lock engage and release timed in milliseconds, a steering-angle lock taper, per-car geometry for the slip readout and a per-car torque ceiling.
- Safety work: the learn sweep refuses to run in a moving car, stale CAN inputs fall back to safe values, control state is mutex-guarded, a stalled CAN controller revives itself.
- A host-runnable test suite (`pio test -e native`) and a release build with debug output off.

## Contents

- [Before you flash: upgrading](#before-you-flash-upgrading)
- [Overview and hardware](#overview-and-hardware)
- [Purchase](#purchase)
- [Supported platforms](#supported-platforms)
- [Non-VW generations](#non-vw-generations)
- [Modes](#modes)
- [Status LED](#status-led)
- [Basic tab: when lock is allowed](#basic-tab-when-lock-is-allowed)
- [Expert mode](#expert-mode)
- [Calibrate: Learn, lock calibration and geometry](#calibrate-learn-lock-calibration-and-geometry)
- [Long Learn](#long-learn)
- [Frame blocks](#frame-blocks)
- [Changing modes](#changing-modes)
- [CAN broadcast and change-mode request](#can-broadcast-and-change-mode-request)
- [WiFi setup](#wifi-setup)
- [Home WiFi (bridge mode)](#home-wifi-bridge-mode)
- [Backup & Restore](#backup--restore)
- [DashCAN app (Bluetooth)](#dashcan-app-bluetooth)
- [Gauges over WiFi (ESP-NOW)](#gauges-over-wifi-esp-now)
- [Low power mode](#low-power-mode)
- [Bench Mode](#bench-mode)
- [Haldex warnings](#haldex-warnings)
- [Live diagnostics](#live-diagnostics)
- [Fault codes](#fault-codes)
- [CAN sniffing](#can-sniffing-savvycan--gvret)
- [Installation](#installation)
- [Flashing and updating](#flashing-and-updating)
- [Building from source](#building-from-source)
- [PCB and enclosure](#pcb-and-enclosure)
- [Acknowledgements](#acknowledgements)
- [Upstream](#upstream)
- [Licensing](#licensing)
- [Disclaimer](#disclaimer)

---

## Before you flash: upgrading

> [!IMPORTANT]
> **v11 has not been tested by Edge on a bench or in a car yet.** It compiles and the host tests pass. Upstream marks several of its V11 changes as bench-tested only or not yet car-tested. Treat v11.01.0-beta1 as a bench build until that changes.

**From Edge v9 (v9.01.0-beta3) to v11.** This is an OTA update: the partition table is unchanged and your settings are kept. On the first boot:

- **Run Learn Haldex again.** V11 changed what the Haldex is sent, so the saved learn table is cleared on Gen1, Gen2, Gen4, 0CQ, 0AY and VAQ. A GM Gen4 keeps its table.
- **Frame blocks move to V11's defaults.** A mask still on an old default takes the new one, the blocks a unit needs to set the lock are switched on, and a VAQ keeps its saved OEM mask.
- **Car geometry** still on the old Audi TT Mk3 defaults moves to your generation's default car. Numbers you typed in are kept.
- **The Launch PWM floor is gone.** Since upstream V11.00.0 no frame reads it.
- **The home WiFi bridge cannot join a WPA3-only router.** WPA2 and mixed WPA2/WPA3 routers still work. The smaller Espressif libraries that let V11 fit in flash leave WPA3 out.
- **A backup file made before v11** restores everything except the frame blocks, which stay as the unit has them. The old file would switch blocks back on that V11 turned off on purpose.

> [!IMPORTANT]
> **The first v9 flash is over USB.** The Bluetooth release changed the flash layout: the firmware slots got bigger (0x1C0000 each) and the web UI partition smaller (0x70000 at 0x390000). A partition table cannot be changed over the air, so a unit on Edge v8, or on an upstream build from before the Bluetooth release, needs one USB flash. After that, updates work over WiFi again. The update page tells you so if you try a file that will not fit.

Things worth knowing when you move from Edge v8:

- **Settings keys are unchanged.** The module still stores everything in the one `openhaldex` settings area, so a flash that leaves that area alone keeps your settings. The merged image is one file covering flash from 0x0 to the end of the web UI partition, and the settings area inside that range is filled with blank flash, so a merged-image USB flash is a factory reset. To keep your settings, flash the separate parts as shown under [First flash over USB](#first-flash-over-usb). Edge v8 has no Backup & Restore, so write down your Expert table or screenshot it either way. v9 and later units can export a backup (see [Backup & Restore](#backup--restore)).
- **The speed window now gates every lock path.** Disengage under speed, disengage above speed and minimum throttle apply to force modes (TC, hazards, external button) and to Expert mode, not only to the fixed-ratio modes. On Edge v8 those two bypassed the window. If you relied on a force mode locking the car below your "disengage under" speed, lower that setting.
- **From a home network the UI asks for a login.** Over the module's own WiFi nothing changes. See [Home WiFi](#home-wifi-bridge-mode).
- **The learn sweep needs the car stationary** (5 km/h or less). It refuses to start, or aborts, in a moving car.
- **The steering-angle lock taper is on by default on a fresh unit**, with the curve described under [Basic tab](#basic-tab-when-lock-is-allowed). A unit that carries Edge v8 settings keeps whatever its steering setting was.

---

## Overview and hardware

OpenHaldex sits between the car and the OEM Haldex controller. By default it passes everything through (Stock), and in the other modes it rewrites or generates the Haldex's CAN messages to ask for a different amount of lock. The Gen2, Gen4 (including GM) and Gen5 logic and the non-VW units (Volvo and SAAB, and the Ford Kuga and Land Rover units) come from Forbes Automotive; Gen1 comes from A Banging Donk's original project.

The board is built around an **ESP32-C6 Mini** with WiFi and Bluetooth LE. It has ESD and transient protection and a built-in fuse. Forbes designed it to replace the earlier Teensy 4 (OpenHaldex T4) version, which had no wireless and no on-device setup. On the board:

- Two TWAI (CAN) controllers, one to the car's chassis bus and one to the Haldex.
- An external mode-button input and an on-board RGB LED. See [Status LED](#status-led).
- Brake and handbrake switch inputs, and brake and handbrake outputs for the differentials that need them (brake out on Generation 1 and 2, handbrake out on Generation 1). Some of these outputs need a 10k pulldown resistor on certain platforms (a note from the Forbes hardware docs). The two high-side outputs can also drive something else, such as an oil cooler.

![OpenHaldex-C6 board overview](/Images/BoardOverview.png)

The pinout is under [Installation](#installation), and the Gerbers and enclosure are under [PCB and enclosure](#pcb-and-enclosure).

---

## Purchase

Assembled modules are sold by Forbes Automotive if you would rather not build one: **[OpenHaldex C6 Controller - Forbes Automotive](https://forbes-automotive.com/products/openhaldex-controller?utm_source=github&utm_medium=readme&utm_campaign=openhaldex)**. Edge runs on that hardware.

---

## Supported platforms

- Generation 1 - PQ
- Generation 2 - PQ
- Generation 2 - Volvo P2, pre-facelift (early)
- Generation 3 - Volvo P2, facelift (early)
- Generation 3 - Volvo P1, S40 / V50 AWD (early)
- Generation 4 - PQ
- Generation 4 - GM (Vauxhall / Opel)
- Generation 4 - Volvo P3 (bench-tested by Forbes)
- Generation 4 - SAAB 9-3 XWD (early)
- Generation 4 - Ford Kuga Mk1 (bench only)
- Generation 4 - Land Rover Freelander 2 / Evoque (untested)
- Generation 5 - MQB (0CQ)
- Generation 5 - MQB (0CQ VAQ)
- Generation 5 - PQ (0AY)
- Generation 5 - Volvo SPC 31380867 (early)

Generation 3 means the Volvo units. Pick the generation on the **Calibrate** tab. It has to match the car, or nothing else will behave.

---

## Non-VW generations

These came with Forbes's V10 and V11 releases. Most are early: the frames and lock values are a starting point that still needs checking on real cars.

| Generation | Cars | CAN bus | Status from Forbes |
|---|---|---|---|
| Generation 2 - Volvo P2 (Pre-Facelift) | S60, V70, XC70, XC90 up to 2005 | **250 kbit/s** | Standalone, early |
| Generation 3 - Volvo P2 (Facelift) | S60, S60R, V70, XC70, XC90 from 2005 | 500 kbit/s | Standalone, early |
| Generation 3 - Volvo P1 (S40 / V50) | S40 / V50 AWD, 2004 to 2012 | 500 kbit/s | Standalone and normal mode, not car-tested |
| Generation 4 - Volvo (P3) | XC60, V70, XC70, S80 | 500 kbit/s | Standalone and OEM, bench-tested |
| Generation 4 - SAAB 9-3 XWD | 9-3 XWD | 500 kbit/s | Standalone, early |
| Generation 4 - Ford Kuga (Mk1) | Kuga Mk1 | 500 kbit/s | bench only |
| Generation 4 - Land Rover | Freelander 2, Evoque | 500 kbit/s | untested, built from the unit's own firmware |
| Generation 5 - Volvo (SPC 31380867) | cars with the Volvo Gen5 SPC unit | 500 kbit/s | Standalone, early |

- **The bus speed follows the generation.** Choosing the pre-facelift P2, or leaving it, switches both CAN buses between 250 and 500 kbit/s and restarts the controller. The web UI warns and reloads.
- **OEM mode.** The P3 and the P1 edit the car's frames in OEM mode. The other Volvo and SAAB generations pass the car's frames through untouched in OEM mode for now.
- **Volvo P1.** Every mode except Stock shows the module the car's own frames from a logged full-lock reading, with torque and pedal following the lock percentage. The **Volvo P1 Lock Inputs** card on the Calibrate tab shows what is sent and the module's answer. Forbes has not tested this on a car yet.
- **Ford Kuga.** The lock goes through the unit's own torque strategy. Forbes's bench unit never built pressure, so proportional lock is not confirmed.

Expert mode, the speed and throttle limits and the brake and handbrake follow need the car's speed and throttle signals, and its brake signal. On the non-VW cars these are read where the decode is known:

| Generation | Speed | Throttle | RPM | Brake | Handbrake |
|---|---|---|---|---|---|
| Generation 4 - GM (Vauxhall / Opel) | Yes | Yes | Yes | Yes | Yes |
| Generation 4 - Ford | Yes | Yes | Yes | Yes | Yes |
| Generation 4 - Volvo (P3) | Yes | Yes (scale to confirm) | Yes | Yes | Not yet |
| Generation 4 - SAAB 9-3 XWD | Yes | Not yet | Yes | Not yet | Yes |
| Generation 2 - Volvo P2 (Pre-Facelift) | 2002 cars | 2002 cars | 2002 cars | 2002 cars | Not yet |
| Generation 3 - Volvo P2 (Facelift) | Not yet | Not yet | Not yet | Not yet | Not yet |
| Generation 3 - Volvo P1 (S40 / V50) | Yes | Yes | Yes | Yes | Yes |

Forbes checked the Insignia, Focus RS, 2002 Volvo P2 and Volvo P1 decodes against real logs and the Volvo P3 decode on the bench. The SAAB 9-3 decode comes from a published decode. Volvo moves its CAN IDs between model years, so the pre-facelift P2 decode only covers 2002 cars. Every frame is decoded in `include/OpenHaldexC6_canID.h`. A [SavvyCAN](#can-sniffing-savvycan--gvret) log of your car helps fill the gaps.

---

## Modes

| Mode | Behaviour | LED colour |
|------|-----------|------------|
| Stock | OEM behaviour (frames pass through untouched) | Red |
| FWD | Zero lock | Green |
| 75:25 | 30% lock | Cyan |
| 60:40 | 40% lock | Neon pink |
| 50:50 | 100% lock | Blue |
| Expert | Lock from your speed/throttle table | White |

The percentages are the lock the controller asks for. In Stock the controller edits nothing: the car's own signals reach the Haldex as they are, on every generation. In Standalone mode there is no car to pass through from, so Stock holds the clutch open, and the mode button skips Expert. Switching Standalone on while in Stock moves the module to FWD.

If you turn on **Disable Controller** (Settings), the module drops to Stock, and mode changes from the web UI, the app, the buttons and CAN are refused until you turn it back on.

![OpenHaldex Edge web UI: dashboard, live lock trace, expert 3D map and diagnostics](/Images/UIDemo.png)

*Dashboard with the engagement gauge, the last 15 seconds of target against actual lock, the Expert 3D map and Diagnostics.*

The dashboard's Live Data tiles show speed, throttle, rpm and boost, and the engine coolant and oil temperatures on the PQ and MQB cars that send them. **Live Data Refresh** on the dashboard (saved in the browser) can update the live tiles, the engagement gauge and the lock graph 4, 5 or 10 times a second. The rest of the page stays at twice a second.

---

## Status LED

The on-board RGB LED shows the current mode, using the colours in the [Modes](#modes) table. Its brightness is a setting (0 to 255, default 255) in Settings or in the DashCAN app. The LED blinks white four times when the WiFi access point restarts. It is off while the module is asleep in [low power mode](#low-power-mode) and comes back on waking.

**Bench self-test.** Hold the mode button while you power the module up. The LED steps through six colours at full brightness (red, green, blue, pink, cyan, white). Let go of the button: with the two CAN ports wired together, the module runs the CAN loop test once a second. A fast green blink means both directions pass and solid red means a fail. It stays in the test until the next power-up and holds low power off meanwhile. No WiFi is needed. Forbes added it in V11.00.18.

---

## Basic tab: when lock is allowed

The Basic tab holds three guards that apply to every lock path: the fixed-ratio modes, Expert, and the force modes.

| Setting | What it does | Default |
|---------|--------------|---------|
| Disable under speed | No lock below this speed. Car parks, tight manoeuvres. | 0 (off) |
| Disable above speed | No lock above this speed. | 0 (off) |
| Disable under throttle | No lock until the pedal passes this percentage. Coasting. | 0 (off) |

A bound of 0 switches that side off. Lock is allowed only while speed sits inside the window and the pedal is above the threshold. Two more gates are on the Settings tab: **Follow Handbrake** opens the clutch while the handbrake is on, and **Follow ABS** (on by default) opens it while the ABS is braking. When one of these holds lock at 0%, the Haldex Engagement card on the dashboard says which one and what it is set to.

**Lock response times.** How long the commanded lock takes to ramp, in milliseconds for a full 0 to 100% travel. *Engage* (lock-up) defaults to 0, instant. *Release* defaults to 500 ms. A higher number is slower, up to 1000 ms. The **Enable Rate Limiting** switch turns both ramps off for instant changes either way. The same release ramp is what the DashCAN app's "gradual lock release" setting changes.

**Steering gain taper.** Lowers the lock request as the steering angle grows, so the rear axle is not fighting the front in tight turns and car parks. It works on Gen2, Gen4 and Gen5 (0CQ and VAQ) and applies to every mode that produces lock. The default curve is 100% up to 45 degrees, 80% at 90, 50% at 180 and 20% at 360. In the UI you set where the taper starts, where it is fully applied, and the minimum it drops to, and you can drag the five curve points. If the steering signal is missing or stale, the taper switches itself off and lock goes back to the full request. The live angle and applied gain are on the Diagnostics tab, so you can check the reading on your car.

**Throttle override.** Off by default, for rally use. Below the **Start %** pedal (default 40%) the taper works as normal. Between Start % and **Full %** (default 75%) its reduction fades out in a straight line, and at Full % and above the full requested lock holds. For example, where the curve gives 50% at 180 degrees, 57.5% pedal gives 75% and 75% pedal gives 100%.

---

## Expert mode

Expert mode sets the lock target from **speed and throttle** using a table in the web UI. It needs the car's CAN signals for speed and throttle, so it is not available in Standalone.

![Expert mode: speed by throttle lock table with the 3D surface below](/Images/expertmode.jpg)

*Expert mode in the Edge UI: a colour-coded 7 by 7 table over speed and throttle, the live 3D surface below, and a dot that rides the surface as you drive.*

- **Editing.** Tap a cell to edit it. Press and hold to select several cells at once, then set one value for all of them or smooth them.
- **PT cells.** Select cells and press **PT** to make them pass-through. In a PT area the car's own Haldex strategy runs, the same as Stock, and the rest of the map still applies your numbers. A PT cell keeps its number underneath, so PT again brings it back. Between cells the lock blends: PT takes over once the operating point is mostly in PT cells (55% or more) and hands back at 45% or less, with at least 0.25 s in each state. In Standalone there is no car strategy, so a PT cell asks for 0%.
- **3D surface.** The same table drawn as a surface: speed and throttle on the floor, lock as height. The operating-point dot shows where you are right now. Hold a point, slide it up or down and let go to set it; sliding off the chart cancels. PT points are grey and cannot be dragged. The button at the top right opens the chart full screen.
- **Tune slots.** Five named slots are stored on the module, PT cells included. Load and Save As work on the selected slot, and Delete clears it. A tune saved from one phone shows on any other phone. A slot saved before v11 loads with no PT cells.
- **Apply and Restore.** Nothing is written to the Haldex until you apply. Restore goes back to what the module has saved, and the page shows "Unsaved changes" until you apply. Defaults loads the default map into the editor.

The speed window and the steering taper on the Basic tab apply to Expert too.

---

## Calibrate: Learn, lock calibration and geometry

Set this up once per car, top to bottom. Until a learn table exists, the Dashboard shows a dismissible banner saying lock is running on an estimate, and an uncalibrated guess drives worse than Stock. The tab does not block anything; it only nags.

1. **Generation.** Match the car. See [Supported platforms](#supported-platforms). Changing the generation clears the learn table, because the table belongs to the unit it was learned on.
2. **Learn Haldex.** The controller steps through every lock percentage and records what your Haldex delivers, so a request for 40% gives 40%. Run it with the car stationary (5 km/h or less) and Haldex CAN live. Since Forbes's V11.00.15 it runs in any mode and with the ignition on and the engine off. It takes a couple of minutes. If you cancel, or the car starts moving, the previous table is put back. Only a finished sweep replaces it. When a table exists the tab plots it: the commanded correction factor against the measured engagement, with a dashed 1:1 reference line. Points above the line mean your Haldex over-responds, below means it under-responds.
3. **Lock calibration** (0CQ and VAQ). The torque ceiling in Nm, default 220. It lines up the lock you command with the lock the Haldex delivers. Run a Learn, then adjust it until the Sent against Returned line sits on the diagonal. A higher number does not lock harder, and there is one correct value per car. Leave it alone unless the learn chart shows a gap.
4. **Car geometry** (optional). Wheelbase, front and rear track, steering ratio and the speed below which slip is ignored. Each generation has a default car, and **Use defaults for this generation** puts those numbers back. They feed the per-wheel slip card on the Dashboard. They do not change how lock behaves, so leave them alone unless you want that card to be accurate on your car.

A full lock request (50:50, or 100% from Expert or a force mode) always sends the unit's own full-lock value. Below that, the learn table decides what is sent.

**Gen5 Fix Hunting.** Some Gen5 controllers, specifically the 554K variant, take the torque request in a different packing and can hunt at partial lock. Fix Hunting (default off) switches the Motor_11 packing to the other format. The Edge web UI does not have a switch for it; Long Learn tries it for you on the 0CQ when the first sweep falls short, and keeps it when that helps.

---

## Long Learn

If a normal learn is not clean (jumps, plateaus, never reaches 100%), Long Learn finds which frame holds the lock back in your car. On the bench the module sends every frame the Haldex needs and it reaches full lock. In a car, the car's own frames carry its own status (brake, handbrake, gear, ABS), and one of them can stop the Haldex locking fully. Long Learn is on the Calibrate tab. Run it with the car stopped and the engine running. A run takes about 8 to 12 minutes.

"Ours" means the module sends its own whole frame for that CAN ID, as on the bench, and holds the car's copy back. "The car's" means the car's own frame goes through untouched, or nothing if the car does not send that ID. The phases, from Forbes's V11.00.7:

1. **All ours.** Every block ours and every car ID held back: the bench bus, in the car. A full 0 to 100% sweep must reach full lock (90% or more) smoothly. If it does not, it tries again: on the 0CQ with Fix Hunting on and then with the torque ceiling raised in 40 Nm steps up to 500 Nm, on other generations with one more sweep. If it still falls short the run stops and says so, because the problem is then in the unit, the wiring or the hydraulics.
2. **Quick read.** All ours at 20, 40, 70 and 100%, as the reference in the report.
3. **Blocks.** Each block is swapped to the car's frame on its own and read at the same four points, releasing to 0 before each. If 100% then reads below full lock, the block is kept ours. If not, it is switched off. The core (lock-control) blocks stay ours unless you tick the option to test them too.
4. **Unknown car IDs.** Every car ID the module has no block for is let through together. If the lock drops, the IDs are halved and re-tested until one is left, and that ID is held back from the Haldex from then on (up to four IDs). The card has a button to let the held-back IDs through again.
5. **Confirmation.** One full sweep on the final set. If it reaches full lock smoothly, the set and its learn table are kept. If not, every block is left ours with the first sweep's table and the run is marked as an interaction.

Edge adds its speed interlock: Long Learn will not start in a moving car, and it stops and puts everything back if the car goes above 5 km/h, including when the chassis bus has dropped out. Cancelling, or a failed first phase, also puts back the blocks, Fix Hunting, torque ceiling, held-back IDs and learn table you had before.

A **chassis notes** box (saved on the module, up to 200 characters) and **Export report (.txt)** produce a plain text record of the car, the calibration values, the recommended block set, the car's bytes next to ours for each block, the car's state during each test, the sweep log and the stored table. It is useful for sharing a known good layout for a chassis.

---

## Frame blocks

On the Calibrate tab, the **Frame blocks** list shows each CAN frame OpenHaldex can send for your generation, with a switch for each. Switched on, the Haldex gets the module's own whole frame for that ID and the car's copy is held back. Switched off, the car's own frame passes through untouched. The rule is the same in normal and Standalone mode. Changes apply immediately and are saved per generation, and **Reset to Defaults** restores the generation's standard set. The blocks a unit needs to set the lock cannot be switched off.

You would use this to find which frame upsets a learn or raises a fault code, to tailor a car that behaves unusually, or to add and remove signals while developing a new feature. Most users never need to touch it; Long Learn does the same job automatically. It applies only to the generation currently selected.

---

## Changing modes

**On-board button.** A short press cycles Stock, FWD, 50:50, 60:40, 75:25, Expert, then back to Stock. In Standalone mode Expert is skipped. A long press clears the WiFi password and restores the default network name, then the access point restarts in first-run setup mode. See [WiFi setup](#wifi-setup). Holding the button while powering up starts the [bench self-test](#status-led).

**External button.** A short press cycles modes the same way. If you set **External button** to "Hold: Force Mode" in Settings, a short press does nothing and holding the button engages the force mode you chose for it until you let go.

**WiFi.** The web UI at `192.168.1.1` or `openhaldex.local`.

**CAN.** Send a mode number to `0x6A0`. See [CAN broadcast and change-mode request](#can-broadcast-and-change-mode-request) below.

**Force modes from the car's own signals.** Each of these is optional, off by default, and set up on the Settings tab. Each has its own target mode. A priority setting decides which one wins when more than one is active, and the drive mode select always comes last.

- **TC / ESP button.** Pressing the traction control button to switch ESP off triggers force mode. The module reads the ESP-disabled bit (byte 7 on PQ, byte 6 on MQB). On the Volvo P1 the DSTC off button does the same.
- **Hazard switch.** While the hazards flash, the force target applies. Read from Blinkmodi_02 (`0x366`) on MQB. Pick FWD as the target and you get a way to open the coupling for towing, recovery or limping home.
- **External button.** The hold behaviour above.
- **Drive mode select (MQB).** On the 0CQ, the 0AY on MQB and the VAQ, **Use Drive Mode to Force Mode** picks a mode for each drive profile. The defaults are Comfort to Stock, Sport to 60:40, Race to 50:50 and Individual to Expert, and N/A leaves the mode alone. The profile is read from Charisma_07 (`0x3E8`, byte 1 bits 0 to 3), or from the engine's requested mode in Charisma_01 (`0x385`, byte 2) when the car does not send Charisma_07 on the Haldex's bus; that one cannot tell Individual apart. With no Charisma frame for 3 seconds the drive mode forces nothing. The header shows a drive mode force as, for example, `Expert (Sport>60:40)`, and the **Drive Mode** card on the Diagnostics tab shows the profile, where it was read from, what the gateway asks the Haldex for, what the Haldex reports and what is being forced. The profile and mode numbers come from the MQB K-matrix and [jilleb/MQB-FPA](https://github.com/jilleb/MQB-FPA). Forbes checked the reading against their own MQB logs; forcing a mode from it has not been driven on a car yet.

---

## CAN broadcast and change-mode request

One setting, **Broadcast over CAN** (Settings, on by default on a fresh unit), switches on both of these:

- the module reads mode-change requests on `0x6A0`;
- the module sends its state on `0x6B0`.

> [!NOTE]
> Turning this on puts two CAN IDs on your bus. Check nothing else on the car already uses them.

### Change-mode request

Send a standard 11-bit frame to `0x6A0` with the mode number in byte 0 (`data[0]`). If you send 8 bytes, set the unused ones to `0x00`. With Broadcast over CAN off the module ignores the frame, and a value above 5 is ignored too. The request goes through the same mode rules as the buttons, so it is refused while the controller is disabled.

| CAN ID | Byte 0 | Mode |
|--------|--------|------|
| `0x6A0` | `0x00` | Stock |
| `0x6A0` | `0x01` | FWD |
| `0x6A0` | `0x02` | 50:50 |
| `0x6A0` | `0x03` | 60:40 |
| `0x6A0` | `0x04` | 75:25 |
| `0x6A0` | `0x05` | Expert |

The request is read from the chassis bus.

### Broadcast state

The module sends this on `0x6B0` every 200 ms, as 8 data bytes, while the Haldex has been heard in the last 5 seconds. Once the Haldex goes quiet the broadcast stops, so it does not keep a parked car awake. It also stops in Analyzer Mode. Aftermarket ECUs or displays can use it to show the Haldex state.

```
data[0] = reserved (always 0)
data[1] = 1 when Standalone mode is on, otherwise 0
data[2] = engagement raw byte returned by the Haldex
data[3] = lock target percent requested by the firmware (0-100)
data[4] = vehicle speed in km/h, clamped at 255
data[5] = mode override flag
data[6] = current mode number (0-5, same numbers as the request table)
data[7] = pedal value (0-100%)
```

---

## WiFi setup

1. Join the access point **OpenHaldex-C6** (you can rename it).
2. Open `192.168.1.1` or `openhaldex.local` in a browser.

### First power-up: set a password

A fresh or factory-reset module has no password. The access point comes up open, but only so you can reach one page: the browser is sent to `/setup`, which asks for a WiFi password and confirmation. Nothing else on the module answers until you set it, and CAN injection from the analyzer port is refused. Once you submit, the access point restarts protected with that password and the setup page closes. The password is the **WPA2 password of the access point** and also the sign-in for the [home-network side](#home-wifi-bridge-mode). It must be 8 to 63 characters.

There is no default password and nothing to build or flash to set one.

**Changing it later.** The WiFi Access Point card on the Diagnostics tab changes the network name and password. The access point always needs a password, so there is no "open" option there.

**Forgotten it?** Long-press the mode button on the unit. That clears the password and restores the default network name, and the setup page asks for a new one. Anyone with physical access to the module can do this, which is the intent: the unit is in your hands.

### Connecting from a phone

Use your phone's normal WiFi settings, not its Personal Hotspot. The module is the access point: it broadcasts its own network like a router does, and your phone joins it.

The module has no internet connection and does not need one. Your phone will say the network has no internet. That is expected; dismiss it. If your phone keeps dropping the network because of that warning, choose "Stay connected". The module answers the phone's internet check with a bare 404 (so no sign-in page opens) and hands out no gateway or DNS, so the phone keeps using mobile data for everything else. That includes the [GitHub update check](#updating-over-wifi), which normally works straight from the module's own WiFi.

Do not use your phone's Personal Hotspot for this. A hotspot shares your phone's data with other devices, which is not what is needed here. If you get stuck, forget the network on the phone and join again; the module runs the same whether or not anything is connected.

---

## Home WiFi (bridge mode)

Optional. The module can also join a home or garage WiFi network as a client while keeping its own access point running. Then it is reachable at `openhaldex.local`, or at the address the card shows, from any phone or laptop already on that network, without switching WiFi to the module. It is also the way to update or back up from a laptop at home, and the fallback for a phone that drops mobile data on the module's own WiFi. Leave the field blank and nothing changes.

Set it up on the **Diagnostics** tab under **Home WiFi (Bridge Mode)**: pick the network from the scan (or type a hidden one), enter its password, press **Save & Apply**. The card then shows the connection state, the address and the signal strength. The same card is repeated on the **Update** tab, because this is the fallback when the GitHub update check cannot get internet from the module's own WiFi. Endpoints: `GET/POST /api/wifi/sta` with `{ssid, password}` (an empty `ssid` turns it off), `POST /api/wifi/sta/reset` and `GET /api/wifi/scan` (asynchronous; poll until `scanning` is false).

> [!IMPORTANT]
> Putting the module on your home network means other devices on that network can reach it. So a browser coming in through the home network has to sign in: user name `admin`, password your access point's WiFi password. The check covers every page and every `/api` and `/ota` request. A phone joined directly to the module's own access point does not sign in; joining that network already needed the password. The CAN analyzer's host-to-CAN injection is also refused for home-network clients.

Things to know:

- **WPA3.** The bridge joins WPA2 and mixed WPA2/WPA3 routers. It cannot join a router set to WPA3 only, because the smaller Espressif libraries leave WPA3 out.
- **One radio.** The ESP32-C6 shares one radio between its access point and the home connection. A scan or connection attempt pulls it off the access point's channel for a second or two. So the module only looks for your home network for 20 seconds after starting, then once every 5 minutes. A saved network cannot keep interrupting the access point while the car is away from home.
- **Sleep.** Bridge mode mostly does not change [low power mode](#low-power-mode). With no CAN traffic and nobody using the UI, the module still sleeps after five minutes and drops off the home network. A browser that has the UI open through your router counts as a user, so an update over the bridge is not cut off.
- **Open networks.** A blank home-network password connects to an open network. The module accepts it; think before you do.
- **The backup tool.** `tools/openhaldex_config.py` signs in over the home network with `--password` (and `--user` if needed), or asks for the password when the module answers 401. The password is not written to the backup file.

---

## Backup & Restore

A USB flash can wipe the settings, and nobody wants to re-type an Expert table. **Diagnostics > Backup & Restore** exports the Expert tune with its PT cells, the steering scale, saved map slots, every setting, the frame blocks of every generation in both modes, the IDs Long Learn holds back, the learn table and the WiFi names to a JSON file, and imports them back in one go. The import checks each step; if the module refuses one, the import stops and says why.

WiFi passwords are write-only on the device. They are never written to the file, and after an import you are asked once for any that were set. The Bluetooth pairing code is also left out of the file.

Older backup files still import. A file made before v11 restores everything except the frame blocks, which stay as the unit has them, and the import result says so. Replaying the old V9 defaults would switch blocks back on that V11 turned off for the units' clutch temperature models.

The same file works from a computer with [`tools/openhaldex_config.py`](tools/openhaldex_config.py), except for the map slots, which only the web UI backs up:

```
python tools/openhaldex_config.py export backup.json
python tools/openhaldex_config.py import backup.json
python tools/openhaldex_config.py import backup.json --tune-only
python tools/openhaldex_config.py --host openhaldex.local --password <your WiFi password> export backup.json
```

The default address is `192.168.1.1`. Over the home network the tool needs the sign-in described under [Home WiFi](#home-wifi-bridge-mode). A backup made with Bench Mode on is imported without switching Bench Mode on while CAN is live. Export before you re-flash. Backup & Restore and Bench Mode were contributed upstream by louij2 (PR #39).

---

## DashCAN app (Bluetooth)

The module talks Bluetooth LE to the **DashCAN** phone app, so the basics are on the phone without joining the module's WiFi. The web UI stays the place for everything else (Expert map, learning, generation, frame blocks, updates). Bluetooth was contributed upstream by danati (PR #44).

**From the app:**

- **Live.** Mode buttons, controller on/off, lock target and actual, speed, throttle, rpm, boost, steering angle, CAN health and Haldex warnings.
- **Settings.** The ones you change per situation: force modes, brake and handbrake release, the speed and throttle window, steering-angle scaling, gradual lock release and its rate, live diagnostics and LED brightness. A change on the web UI shows in the app and the other way round. The app's release rate sets the same millisecond release ramp as the web UI.
- **Haldex diagnostics.** The live diagnostics readings, as on the web UI. Needs [Live diagnostics](#live-diagnostics) switched on.
- **Gauges.** AWD Lock, AWD Lock Target, Steering and the Haldex temperatures for the app's dashboards and drive recordings.

**Connecting.** Bluetooth is on by default. The module appears as `OpenHaldex-XXXX` (the last two bytes of its address) and the app connects to the first one in range, or you pick it on the app's Bluetooth screen. Live data needs no pairing. The first change from a phone pairs it:

- The **first phone** pairs without a code (it may just ask you to confirm).
- After that, **every new phone needs a 6-digit pairing code**, shown on an already paired phone and in the web UI.

**On the module.** The Bluetooth card on the Diagnostics tab has the enable switch, a phone-connected indicator, the pairing code and **Forget Paired Phones**. Forgetting removes every paired phone, makes a new code, and lets the next phone pair without one (also forget the device in the phone's own Bluetooth settings). Bluetooth sleeps with the WiFi in [low power mode](#low-power-mode).

> [!NOTE]
> Until the first phone has paired, on a new module or right after Forget Paired Phones, anyone in Bluetooth range could be that first phone. Pair yours straight away. Firmware is never updated over Bluetooth.

The protocol is written up in [`documents/MOBILE_APP_OPENHALDEX.md`](documents/MOBILE_APP_OPENHALDEX.md), so other apps can use it.

---

## Gauges over WiFi (ESP-NOW)

The module broadcasts its live state over ESP-NOW, a short-range WiFi link that needs no router, so a Forbes **can2gauge** CAN gauge can show the Haldex with power only and no CAN connection. About ten times a second it sends the mode, generation, lock target and actual, speed, rpm, throttle, per-wheel slip, the Long Learn progress and the live diagnostics values. This was added upstream by Forbes Automotive.

With control allowed, a gauge can also change the drive mode, change the generation, start, cancel or clear a Learn, start or cancel Long Learn, switch Standalone and Use CAN if Available, and switch the controller on and off. Generation, Standalone and learn commands are only accepted with the car stopped (or no chassis CAN at all), and none of them while a Long Learn runs. Every command is signed with the **WiFi password** and carries a one-use number from the module, so a gauge only works if it knows the same password, and a captured command cannot be replayed. The password is not sent. With analyzer mode on, commands are refused.

**Relay CAN frames to gauges** (off by default) sends the car's chassis frames to the gauges as well, as the car sent them: every frame, or each ID up to 50, 20 or 10 times a second. A gauge with power only can then decode the car itself. Forbes had not tested the relay on hardware when they added it.

The settings are on the Diagnostics tab, in the *Gauges over WiFi (ESP-NOW)* card. The two switches default to on:

- **Send status to gauges.** Off stops the broadcast and the link.
- **Allow gauges to change settings.** Off keeps the broadcast but refuses every command.

ESP-NOW follows the WiFi access point: it starts when the access point is up and stops before the WiFi goes to sleep, so a gauge goes quiet while the car is parked in [low power mode](#low-power-mode). The settings are part of Backup & Restore.

---

## Low power mode

The module is made to live on a **permanent +12 V** feed. Upstream quotes about 14 mA asleep (car off, WiFi off, CAN quiet) and about 50 mA awake. Those figures are Forbes's and have not been measured on Edge builds. Edge differs in one way that matters: it does not use automatic CPU light sleep (see Layer 2), so it probably draws more than that asleep. Treat the numbers as a guide.

There are three layers, each building on the one before. All are set on the Settings tab. A running Learn or Long Learn, an OTA upload and the bench self-test hold low power off.

### Layer 1: idle AP shutdown (on with CAN Sleep, which is on by default)

After **5 minutes** with no WiFi clients, no one with the UI open, and the chassis bus below the wake threshold, the module shuts down the WiFi access point, Bluetooth, the ESP-NOW gauge link and the LED. Turning **CAN Sleep** off keeps them up permanently. When the frame rate rises above the threshold again (car unlocked or started), WiFi comes back on its own.

### Layer 2: CAN Sleep (on by default)

The **CAN Sleep** switch turns the sleep logic on. With it on, the CPU clock scales between 40 and 160 MHz, following load. The CAN transceivers stay powered and listening, so the first frame above the threshold wakes the module.

Edge keeps the CPU running while the module is "asleep". Upstream lets the CPU light-sleep, but on the C6 the CAN controller can power down in light sleep and come back stopped, with nothing to wake it, which leaves a dead module until a replug. Edge turns automatic light sleep off, so the CAN receive task, the frame counter and the wake check always keep running, and a stopped CAN controller is restarted on its own.

The clock limits are set at boot, so toggling CAN Sleep takes full effect after a restart. This layer is the recommended starting point.

### Layer 3: CAN Sleep (Aggressive) (off by default, builds on Layer 2)

**CAN Sleep (Aggressive)** keeps everything above and also:

- puts the CAN transceivers in standby;
- drops the CPU minimum clock to 10 MHz;
- trims the WiFi transmit power;
- wakes by interrupt: each CAN receive line triggers on the first bus edge and brings the transceivers back within microseconds.

Use it when the car sits unused for days and you want the lowest standby current.

### How to set it up

Every car idles its CAN bus at a different rate, so the **LP Wake Threshold** (default 1100 frames per second) has to sit just above your car's parked rate. While the chassis bus is at or above the threshold the module stays awake; below it, it sleeps.

**Gen5: automatic.** Selecting a Gen5 generation asks *Enable CAN sleep and set it up automatically?* (and asks again whenever you switch back to Gen5). Say yes, then just use the car. The next time it is left with no phone connected, the module:

1. switches on CAN Sleep and CAN Sleep (Aggressive);
2. waits until the car is parked: speed 0, engine off and ignition off (`ZAS_Kl_15` in Klemmen_Status_01, `0x3C0`), with real CAN seen since power-up;
3. averages the chassis frame rate for **15 minutes**, restarting the count if a phone connects, the ignition comes on or the car moves;
4. sets the LP Wake Threshold to that average plus 300 frames per second (rounded up to 10) and saves it.

It runs once. Sleep stays off until it has finished, so the module never sleeps on a wrong threshold. The Controller Options card shows *armed* or the measured average; tick the switch again to repeat it.

**Manual (any generation).**

1. Park and lock the car. Wait 15 minutes, or until the chassis bus goes quiet.
2. Stay joined to the module's WiFi, which keeps it awake. On the Settings tab watch the **Chassis fps** and **Haldex fps** counters and note the highest reading while the car sleeps. Some cars go fully quiet; others keep a gateway heartbeat of several hundred frames per second.
3. Set the **LP Wake Threshold** a few hundred above that reading, for example 1100 for a car parked at 800.
4. Make sure **CAN Sleep** (and optionally **CAN Sleep (Aggressive)**) is on, then disconnect from the WiFi.

The module now sleeps and wakes when the frame rate rises above the threshold.

> [!NOTE]
> **Standalone mode:** with no chassis bus the slider does not apply. The module wakes on a fixed 50 frames per second of Haldex-bus traffic.

> [!NOTE]
> **Switched-ignition installs:** if the module is already powered off with the ignition, low power mode saves little and is optional.

A computer on the module's USB port keeps the WiFi up, so you can use the dashboard on the bench without a CAN source.

---

## Bench Mode

The module cannot tell a car that is wired up and asleep from no wiring at all: both look like zero CAN traffic. So on the bench with CAN Sleep on, the WiFi drops after five minutes. **Bench Mode** (Settings, under CAN Sleep) holds the WiFi up regardless.

It clears itself. The moment either CAN bus shows traffic, Bench Mode switches itself off and saves that, and normal sleep resumes, so it cannot weaken the battery protection once the unit is in the car. The UI also greys the switch out while CAN is detected, and the module ignores an attempt to turn it on while CAN is live.

---

## Haldex warnings

Since Forbes's V11.00.0 each generation's own health bits are decoded the way the unit's code sets them. When the Haldex reports a fault, limp, over-temperature, the AWD lamp, a temperature sensor fault or a stored fault, a red **Haldex Warning** card at the top of the dashboard names it, and the Haldex data card shows each one next to the Haldex temperature. A generation whose health bits are not known shows blanks. The Haldex state legend on the dashboard decodes the state byte for the selected generation, and the Diagnostics tab shows **ABS Braking (CAN)**.

---

## Live diagnostics

OpenHaldex can ask the Haldex for live measurements and show them in the web UI, as a scan tool would. This uses the module's diagnostic channel, so it is **off by default** (Settings > **Enable Live Diagnostics**). It picks the protocol from the generation you set.

> [!WARNING]
> On some cars Live Diagnostics can log fault codes or light dash warnings, such as the AWD lamp. If you see this, switch it off; nothing else is affected.

Forbes traced every value back to where the unit's own firmware gets it (V11.00.10). The labels say which values a sensor measures and which come from the unit's own models or commands.

- **Gen5 (0CQ, 0AY, VAQ): UDS** over ISO-TP. Supply voltage, two module temperature sensors (VCDS calls the second one "clutch temperature"; both sit in the control unit), the cooling fin temperature (a model in the unit's firmware), pump motor current, pump duty and pump voltage, the clutch torque applied, and the front to rear axle speed difference (not on the VAQ). Temperatures show `--` when the decoded value is not plausible. Forbes checked the temperature scaling against VCDS on heat-soaked bench modules.
- **Gen2 and Gen4: KWP2000 over VW TP2.0.** The module opens a TP2.0 channel, starts a diagnostic session and reads the measuring blocks. Gen4: oil temperature, clutch plate temperature (a model), supply voltage, the clutch pressure target, the torque command, valve duty and current, pump duty and current. Gen2: oil temperature, measured oil pressure, supply voltage, the brake switch and the CAN status, and behind the unit's security login, pump current and the valve readings. If a Gen2 unit ever refuses the login key, the module saves that and stops trying, even after a reboot, and the card shows a warning with **Allow one more try**. Forbes fixed the Gen2 login in V11.00.17 and has not tested it on a car.
- **Ford Kuga: Ford KWP2000** on 0x761 / 0x769 in the unit's normal session: oil temperature, supply voltage, measured pressure, pressure target, valve current and pump current. The pressure figures in bar are provisional.
- **Volvo P2, P3 and P1: Volvo D2.** The oil temperature, read every 2 seconds and shown on the Haldex temperature tile. The P1 reading is not tested on a car.

With Live Diagnostics on, the Dashboard's standard Haldex data card is replaced by the card for that protocol.

If VCDS, ODIS or another scan tool is connected, the module detects its requests on the bus and pauses its own polling until the tool goes quiet, so the two do not collide. If a tool still will not connect, switch Live Diagnostics off. Extra CAN traffic can cause spurious dash errors.

**Diagnostic tester reads.** Separately from the polling above, OpenHaldex answers three supplier-specific data identifiers on the Haldex address, so a tester on the OBD port (such as the Rokketek gauge) can use them: the lock command and engagement (`0xFDA0`), per-corner wheel slip (`0xFDA1`), and a write to set the drive mode (`0xFDA2`). The slip values are each wheel's speed against what the steering geometry predicts, so a straight launch and a mid-corner break-loose both read as real slip. The four slip values are also on the Dashboard.

---

## Fault codes

The **Fault Codes** card on the Diagnostics tab reads and clears the Haldex module's own fault codes, the way a scan tool would. **Clear** wipes them and reads again straight away, so a code that comes straight back shows up.

| Generation | Protocol |
|---|---|
| Generation 1 | K-line only, use VCDS |
| Generation 2 and Generation 4 | KWP2000 over VW TP2.0 |
| Generation 5 (0CQ, 0AY, VAQ), Volvo SPC, Land Rover | UDS over ISO-TP |
| Volvo P2 (Gen2 and Gen3), Volvo P3, Volvo P1 | Volvo D2 over CAN, module `0x1A` |
| Ford Kuga | Ford KWP2000 |
| GM, SAAB | not yet |

Live Diagnostics pauses while a read or clear runs, and a connected scan tool always has priority. Forbes proved the reader on a Volvo P3 bench unit. The VAG generations use the channels Live Diagnostics already uses but have not been read on a module yet, and the Volvo P1 and Land Rover readers are untested. Over USB, the serial lab commands `FAULTS` and `FAULTSCLR` do the same.

---

## CAN sniffing (SavvyCAN / GVRET)

Switch on **Analyzer Mode** in Settings to capture CAN frames from both buses.

> [!NOTE]
> Since Forbes's V11.00.18 the controller keeps running in Analyzer Mode, and the frames it sends the Haldex are logged next to the Haldex's replies. Put the module in Stock first for a stock capture. Analyzer Mode stops the `0x6B0` broadcast.

The analyzer speaks GVRET to SavvyCAN, over WiFi (TCP port 23) or over the USB serial port. Choose with the **SavvyCAN via WiFi** and **SavvyCAN via Serial** switches.

1. Join the module's WiFi and enable SavvyCAN via WiFi in Settings.
2. In SavvyCAN: Connection > Add New Device Connection > Network Connection (GVRET).
3. IP `192.168.1.1`, port `23`, CAN speed `500000` (`250000` with Generation 2 - Volvo P2 (Pre-Facelift) selected).

For USB, connect the module with a USB-C cable, enable SavvyCAN via Serial in Settings, then in SavvyCAN add a new device connection, Serial Connection (GVRET), pick the module's COM port and set the speed to 500000. No WiFi is needed.

The SavvyCAN feature comes from Chris (meatro)'s OpenHaldex-S3. It is the easy way to see what the car says on its bus when you want to add a feature.

Receiving is always allowed. **Host-to-CAN injection** (sending frames from SavvyCAN onto the car's bus) is refused until the access point password is set, and always refused for a client that came in through the home network. The decision is made per client when it connects.

**Recording from a laptop.** [`tools/can_capture.py`](tools/can_capture.py), contributed by Luca C, turns analyzer mode on, records each step of a test as a named phase over the same WiFi link, then turns analyzer mode off again. `analyze` lists every ID on each side, names what it can from a DBC and the firmware's own ID list, and shows the IDs that change between phases:

```
python tools/can_capture.py --host 192.168.1.1 capture armed --seconds 30
python tools/can_capture.py --host 192.168.1.1 capture locked --seconds 30
python tools/can_capture.py analyze --dbc vw_pq.dbc
```

If a capture is interrupted, run `python tools/can_capture.py --host 192.168.1.1 off`. The tool sends no sign-in, so run it on the module's own WiFi.

**CAN Test.** The CAN card on the Diagnostics tab lists the IDs each bus is receiving, and runs a loop test when the module's two CAN ports are wired to each other: each bus sends one marked frame and the other must hear it. The test frames never reach the car's side.

---

## Installation

Forbes's **[Installation & Assembly Manual](docs/INSTALLATION.md)** (print-ready [PDF](docs/OpenHaldex-C6-Installation-Manual.pdf), also on [openhaldex.com](https://openhaldex.com/docs/OpenHaldex_Installation_Guide.pdf)) covers the plug pinout, making up the MX23A plug, the Y-branch wiring and first setup. The rest of this section is carried over from the Forbes README.

> [!TIP]
> ### Optional Plug & Play Harness (Recommended) <!-- deslop-ignore -->
>
> Recommended for quick installation (and removal), typically **under 10 minutes** on Generation 1, 2 and 4 (8-pin).
> Harnesses are ordered separately: one covers Generation 1 to 4, and Generation 5 has its own. <!-- deslop-ignore -->
> The Generation 5 (6-pin) harness is quicker still: <!-- deslop-ignore -->

- Lift the rear seat
- Split the factory 6-pin Haldex connector
- Install your new harness & OpenHaldexC6 Controller <!-- deslop-ignore -->
- Drive it (you could put the seat back down too, if you want!)

> For Generation 1, 2 and 4 (8-pin):

- Remove original connector and install the long end of the harness onto the differential. <!-- deslop-ignore -->
- Route the long end along with the original connector back into the boot floor via. the OEM grommet
- Install and secure the OpenHaldexC6 Controller to the new harness, pairing it with the original plug <!-- deslop-ignore -->

Video: **Installation demo (YouTube Short):** https://youtube.com/shorts/iUkNh9NbyKY?si=IhgqLIi0WM8wXqe9

Video: **Installation demo (YouTube Short):** https://youtu.be/Wu-u-Dz1444

> [!WARNING]
> ### Manual Wiring (No Harness) <!-- deslop-ignore -->
>
> Modules sold without a harness include connector pins for manual wiring. This is a little harder and more involved than using the optional harness, but following the installation guide above it can still be completed easily. <!-- deslop-ignore -->

Gen1, Gen2 and Gen4 (8-pin):
- Chassis Connector: `1J0-973-714`
- Haldex Connector: `1J0-973-814`

Gen5 (6-pin):
- Haldex Connector  -  `VW 1J0-973-713`
- Vehicle Connector  -  `VW 1J0-973-813`

Build this as a **Y-branch** harness between the two VW 8 or 6-pin connectors, with a long tail to the MX plug. <!-- deslop-ignore -->

Routing summary:

- **Permanent power (Term30) and ground must also be branched to the OpenHaldex controller**:
  - Term30 -> MX Pin 1
  - Ground -> MX Pin 2
  - Gen1, Gen2 and Gen4: the 8-pin connector has no Term30, so take Term15 (pin 1) to MX Pin 1 (the controller then runs with the ignition), or use a separate fused permanent feed
  
- Chassis CAN is taken from the Vehicle side and sent to the controller (6-pin pins shown; on the 8-pin it is pins 7 / 8):
  - Vehicle Pin 5 -> MX Pin 3 (Chassis CAN Low)
  - Vehicle Pin 6 -> MX Pin 4 (Chassis CAN High)

- Returned CAN from the controller then goes to the Haldex side (8-pin: pins 7 / 8):
  - MX Pin 5 -> Haldex Pin 5 (Haldex CAN Low)
  - MX Pin 6 -> Haldex Pin 6 (Haldex CAN High)

Generation 1, 2 and 4 (8-pin):
- Vehicle Connector  -  `VW 1J0-973-714`:

| Pin | Signal | Notes |
|----|------|------|
| 1 | Term15 | Pass-through: Vehicle -> Haldex and branch to MX Pin 1 |
| 2 | Ground | Pass-through: Vehicle -> Haldex and branch to MX Pin 2 |
| 3 | Brake Light | Pass-through: Vehicle -> Haldex |
| 4 | Handbrake | Pass-through: Vehicle -> Haldex |
| 5 | K-Line | Pass-through: Vehicle -> Haldex |
| 6 | N/A | Not Used |
| 7 | Chassis Low | To MX Pin 3 (chassis side) |
| 8 | Chassis High | To MX Pin 4 (chassis side) |

- Haldex Connector  -  `VW 1J0-973-814`:

| Pin | Signal | Notes |
|----|------|------|
| 1 | Term15 | Pass-through: Vehicle -> Haldex |
| 2 | Ground | Pass-through: Vehicle -> Haldex and branch to MX Pin 2 |
| 3 | Brake Light | Pass-through: Vehicle -> Haldex |
| 4 | Handbrake | Pass-through: Vehicle -> Haldex |
| 5 | K-Line | Pass-through: Vehicle -> Haldex |
| 6 | N/A | Not Used |
| 7 | Haldex CAN Low | From MX Pin 5 (Haldex side) |
| 8 | Haldex CAN High | From MX Pin 6 (Haldex side) |

![Generation 1, 2 and 4 (8-pin) Y-branch wiring: pins 1 to 5 straight through, Term15 and ground spliced to MX pins 1 and 2, chassis CAN (pins 7 / 8) to MX 3 / 4, MX 5 / 6 back to Haldex pins 7 / 8](/Images/openhaldex-harness-gen1-2-4-8pin.png) <!-- deslop-ignore -->

Generation 5 (6-pin):
- Vehicle Connector  -  `VW 1J0-973-813`:

| Pin | Signal | Notes |
|----|------|------|
| 1 | Term15 | Pass-through: Vehicle -> Haldex |
| 2 | Ground | Pass-through: Vehicle -> Haldex and branch to MX Pin 2 |
| 3 | Term30 | Pass-through: Vehicle -> Haldex and branch to MX Pin 1 |
| 4 | N/A | Not used |
| 5 | Chassis Low | To MX Pin 3 (chassis side) |
| 6 | Chassis High | To MX Pin 4 (chassis side) |

- Haldex Connector  -  `VW 1J0-973-713`:

| Pin | Signal | Notes |
|----|------|------|
| 1 | Term15 | Pass-through: Vehicle -> Haldex |
| 2 | Ground/MALT | Pass-through from Vehicle side |
| 3 | Term30 | Pass-through from Vehicle side |
| 4 | N/A | Not used |
| 5 | Haldex Low | From MX Pin 5 (Haldex side) |
| 6 | Haldex High | From MX Pin 6 (Haldex side) |

![Generation 5 (6-pin) Y-branch wiring: pins 1, 2 and 3 straight through, Term30 and ground spliced to MX pins 1 and 2, chassis CAN (pins 5 / 6) to MX 3 / 4, MX 5 / 6 back to Haldex pins 5 / 6](/Images/openhaldex-harness-gen5-6pin.png) <!-- deslop-ignore -->

### MX23A12NF Connector Pinout

| Pin | Signal | Notes |
|----|------|------|
| 1 | Vbatt | +12 V |
| 2 | Ground/MALT | Ground |
| 3 | Chassis CAN Low | To chassis/ECU side |
| 4 | Chassis CAN High | To chassis/ECU side |
| 5 | Haldex CAN Low | To Haldex differential |
| 6 | Haldex CAN High | To Haldex differential |
| 7 | Switch Mode External | +12 V to activate |
| 8 | Brake Switch In | +12 V input |
| 9 | Brake Switch Out | Gen1 / 2 differentials only |
|10 | Handbrake Switch In | +12 V input |
|11 | Handbrake Switch Out | Gen1 differentials only |

---

## Flashing and updating

### First flash over USB

Connect the module with a **data-capable USB-C cable**; power-only cables will not work.

Each tagged [release](https://github.com/Kile-Thomson/OpenHaldex-Edge/releases) attaches one merged image, `openhaldex-c6-<tag>-merged.bin`. It holds the bootloader, partition table, firmware and web UI, so it is a complete flash-from-scratch build. Flash it at offset `0x0`:

```sh
esptool.py --chip esp32c6 write_flash 0x0 openhaldex-c6-<tag>-merged.bin
```

Or drag it into a browser flasher such as [ESP Web Tools](https://web.esptool.js.org/): connect the module, press Connect, pick its serial port, then flash the file at offset 0. Do not use Forbes's Module Software Updater page for Edge. It flashes their firmware, not this one. `SHA256SUMS.txt` is attached so you can check the download. The release also carries the separate app, littlefs, bootloader and partition binaries.

The merged image blanks the settings area, so flashing it resets the module's settings.

**Keeping your settings (Edge v8 to v9 or later).** The settings area sits at the same place (`0x9000`) on v8 and later, and later versions read v8's settings. To keep them, flash the separate parts and clear the boot selector so the module starts the new firmware:

```sh
esptool.py --chip esp32c6 erase_region 0xd000 0x2000
esptool.py --chip esp32c6 write_flash \
  0x0      bootloader.bin \
  0x8000   partitions.bin \
  0x10000  openhaldex-c6-<tag>-app.bin \
  0x390000 openhaldex-c6-<tag>-littlefs.bin
```

The offsets come from the v9 partition table, which v11 keeps; the release's `manifest.json` on the `ota` branch lists the same ones. Write down your Expert table anyway, in case something goes wrong. Once you are on v9 or later, export a backup before any USB flash.

### Updating over WiFi

Once a module is on the v9 flash layout, update it from its **Update** tab. Nothing on the module fetches from the internet itself: your browser gets the files and pushes them to the module.

**Update from GitHub.** The browser needs internet while it can still reach the module. On the module's own WiFi the phone normally keeps mobile data (see [Connecting from a phone](#connecting-from-a-phone)), so the check works as it is. If your phone drops mobile data there anyway, or you are on a laptop at home, use [Home WiFi](#home-wifi-bridge-mode): join the module to your router, put the device on the same network, and open the address the Home WiFi card shows.

1. Press **Check for updates**. The page contacts the module first, then fetches the release list from this repository's `ota` branch on GitHub, with a mirror as a fallback. If there is no internet it reads the module's bridge status and tells you what to do: join the network the module is on, fix a dropped link, or set up Home WiFi.
2. Pick a version. Newer stable releases are listed; tick **Show beta / older versions** for the rest. The **Latest build** channel also offers the newest release again, for when its files were rebuilt in place after a fix landed. Going backwards is allowed, and the confirm warns that an older release may not have this page. Releases whose files cannot fit this flash layout are not listed.
3. Press **Install**. The page shows six stages (get UI, flash UI, verify, get firmware, flash firmware, reboot) with elapsed time. The web UI goes first, then the firmware, and the page waits for the reboot.

Keep the page open and the screen on during an install. The first page load after an update fetches the new web UI shell.

**Update from a File.** A card on the same tab takes a file you already downloaded, with no internet needed. Give it the release's merged image (it updates firmware and web UI together) or a bare `firmware.bin` or `littlefs.bin`; it works out which from the file's first bytes. A merged image is split by flash offset, and the bootloader, partition table and settings are never touched.

**From the command line.** The module takes an HTTP upload to `/ota/update` (merged image, firmware or web UI image) or `/ota/update/fs` (web UI image only). It does not speak espota, so PlatformIO's `--upload-port <ip>` will not work.

```sh
curl -F "update=@firmware-merged.bin" http://192.168.1.1/ota/update
curl -F "filesystem=@littlefs.bin" http://192.168.1.1/ota/update/fs
```

Through the home network add `-u admin:<your WiFi password>`. `GET /ota/check` reports whether an update is allowed right now and why not.

**Safety gate.** In the bench (no CAN detected) updates are allowed any time. In the car, an update needs the car stationary, both CAN buses healthy and no Haldex temperature fault. The check runs once when the upload starts and again before the restart; the mode does not block an update, and the module drops to Stock when one starts. If the car is no longer safe at the end, the new firmware is kept and starts at the next power-on. A new firmware image boots in a pending state and is confirmed only after the web UI has been reached on it or after 60 seconds of uptime. If it crash-loops before then, the bootloader goes back to the previous firmware. A web UI update unmounts the filesystem while it writes, and if one fails partway the module serves a built-in recovery page at `/` where you can upload again, so a bad web UI flash does not strand the unit.

> [!NOTE]
> USB remains the way to do a first flash or to recover a module that will not boot. OTA is for modules already running v9 or later.

---

## Building from source

```sh
pio run -e esp32c6 --target upload       # build and flash over USB
pio run -e esp32c6-release                # release build, debug output off
pio run -e esp32c6-release -t buildfs     # web UI image
python scripts/merge_firmware.py --build-dir .pio/build/esp32c6-release
pio test -e native                        # host test suite, no hardware needed
```

Building needs PlatformIO Core 6.2.0 or newer. `platformio.ini` gives the project its own PlatformIO core folder (`core_dir = C:/.platformio-openhaldex`), because `custom_sdkconfig` makes pioarduino rebuild Espressif's libraries smaller inside the packages folder, and other ESP32 projects share that folder. The first build there downloads the platform and rebuilds the libraries once, which takes a while. On Linux or macOS, set `PLATFORMIO_CORE_DIR` to a folder of your own.

`tools/gzip_webui.py` runs before each build and packs a copy of `data/` for the web UI image: the UI script gzipped as `ui.js.gz`, a small plain `app.js` and a plain `index.html`, so older firmware still accepts the image. `data/` itself is not changed.

CI builds, tests and packages each tagged release, and publishes the update feed that the Update tab reads.

---

## PCB and enclosure

The Gerbers, schematic, BOM and 3D model are in [`PCB/`](PCB/), and the enclosure files in [`Enclosure/`](Enclosure/), as published by Forbes Automotive. Use them to make your own units if you wish. Pinout and function stay the same across the supported enclosure versions.

The V3 enclosure is a shell and a base, held together by four M3 x 10 button head screws that go up through the base and the PCB into M3 heat-set inserts in the shell. The [Installation & Assembly Manual](docs/INSTALLATION.md) covers the assembly.

![OpenHaldex-C6 V3 enclosure assembly: button pin, shell, PCB, base and screws coming together](/Images/enclosure-assembly.gif)

![OpenHaldex-C6 PCB, top](/Images/BoardTop.png)
![OpenHaldex-C6 PCB, bottom](/Images/BoardBottom.png)

Assembled modules are available from Forbes Automotive: **[OpenHaldex C6 Controller](https://forbes-automotive.com/products/openhaldex-controller?utm_source=github&utm_medium=readme&utm_campaign=openhaldex)**.

---

## Acknowledgements

- **Forbes Automotive** - the OpenHaldex-C6 platform: the reverse engineering and open-source implementation for Gen2, Gen4 and Gen5 Haldex systems, the non-VW units, the V11 lock path, the hardware and the installation manual, and the continued work on all of it. Edge exists because of it.
- **louij2** (Luca C) - Home WiFi bridge mode, Backup & Restore and Bench Mode (upstream PR #39), the lock gate reasons (PR #54), the CAN broadcast and OTA fixes (PR #56 and #57), the gzipped web UI (PR #58) and `tools/can_capture.py` (PR #60).
- **danati** - Bluetooth LE for the DashCAN app, bigger OTA slots and the lock-release fix (upstream PR #44).
- **A Banging Donk** - [the original OpenHaldex project](https://github.com/ABangingDonk/OpenHaldexT4) for Gen1 vehicles.
- **Chris "meatro" (SpringfieldVW)** - [OpenHaldex-S3](https://github.com/meatro/OpenHaldex-S3) (MIT), the origin of the CAN analyzer / GVRET (SavvyCAN) tooling and parts of the map editor. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **jilleb** - [MQB-FPA](https://github.com/jilleb/MQB-FPA), the research into the MQB gateway's drive profile data behind the drive mode select numbers. Used as a reference only; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Arwid Vasilev** - PCB redesign (V1.02).
- **LVT Technologies** - OTA update integration (now deprecated, still appreciated).

---

## Upstream

Edge keeps Forbes's history and tracks **[Forbes-Automotive/OpenHaldex-C6](https://github.com/Forbes-Automotive/OpenHaldex-C6)** as its upstream. To pull their changes:

```sh
git remote add upstream https://github.com/Forbes-Automotive/OpenHaldex-C6.git
git fetch upstream
git merge upstream/main
```

For assembled hardware, official firmware and support, go to the upstream project and [Forbes Automotive](https://forbes-automotive.com/). Their updater page flashes their build, not Edge's.

Edge's firmware is built on upstream V11.00.18. The Forbes `Releases/` binary folder and Discord workflow are not part of this repo; Edge publishes through tagged GitHub releases. Upstream's UI themes and the Update tab's "Release source" switch are not in Edge's UI. Official firmware keeps its settings in a different store, so a unit switched to it would start on defaults. Third-party attribution from the shared lineage is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

## Licensing

OpenHaldex Edge is open source under the [MIT License](LICENSE.md), the same licence as upstream. The firmware, web UI, tools and hardware design files are published so you can build, inspect, modify, redistribute and fabricate a controller for any purpose, commercial use included, as long as you keep the copyright and licence notices.

- Forbes Automotive's original code and hardware design files: MIT, copyright Forbes Automotive.
- Edge's own additions: the same MIT terms, copyright Kile Thomson.
- Portions derived from OpenHaldex-S3 (meatro): MIT, notice preserved.
- The original OpenHaldex (Gen1, ABangingDonk): see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

If you redistribute source or binaries, keep LICENSE.md and THIRD_PARTY_NOTICES.md with them.

---

## Disclaimer

> [!CAUTION]
> This device modifies Haldex behaviour and should only be used **off-road or on a closed course**.
>
> The unit may behave unpredictably and could increase drivetrain wear.
>
> **Use at your own risk.** Forbes Automotive and the Edge contributors are not responsible for damages resulting from the use of this device or software.
