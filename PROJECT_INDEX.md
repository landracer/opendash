<!-- Licensed under Sovereign Individual License v1.0 — see LICENSE file -->
# OpenDash — Project Index & Glossary

> **Central reference for the entire OpenDash codebase.**
> Start here to understand the project, then follow links to detailed documents.
>
> **Last updated:** 2026-12-26 (Left/Right rotation moved to the LVGL **flush path**: the
> object transform HUNG the render pipeline on the ST7701S (splash freeze + IDLE1 WDT),
> so left/right now software-inverse-rotate the full frame in `lvgl_flush_cb()`. Tuned
> per-pod: left **220°**, right **120°**. §Display Rotation updated; the center still
> uses the object transform at 180° and is unchanged. See left/right READMEs + CHANGELOG).
> Previous: 2026-12-07 (Center 180° dash-mount rotation documented — the center uses the
> LVGL object transform because `lv_display_set_rotation` breaks its DIRECT-mode +
> double-FB flush. Center self-OTA (`ota self`) + task-WDT fix: BLE_OTA.md + CHANGELOG).
> Previous: 2026-12-05 (Left/Right 120° dash-mount rotation documented — originally via
> the LVGL object transform; now superseded by the flush-path approach).
> Previous: 2026-10-21 (GPS canon-propagation pass: readme + agent playbook now carry the
> dual-interface truth — the LC76G's I2C CASIC mirror is still the DATA read path, while the
> hand-wired native-UART command path (`gps/main/uart_bridge.c`, mandatory mod) is what REVIVED
> the node; residual pre-surgery claims in `gps/INTENSIVE_TODO.md`, `wiki/gps-unit.md` and
> `wiki/LC76G-I2C-GPS-Driver-Guide.md` re-factored into explicit past-tense historical framing;
> legacy `left-right/README.md` de-present-tensed likewise; docs-lint check #8 now machine-guards
> this drift class (every live GPS-domain doc must name uart_bridge); serial examples unified).
> Previous: 2026-10-19 (GPS UNFROZEN — owner surgery hand-wired the LC76G
> native UART (TXD→GPIO18, RXD→GPIO17); iteration-8 uart_bridge closed the PAIR
> command loop live; `$PAIR050,100` → **measured ≈10 Hz**. Engine never was deaf;
> only the I2C bridge was read-only. Previous: iteration-7 measured silence on
> the *then-unwired* UART → CLOSED-FINAL; vendor Quectel spec vendored)
> LC26G&LC76G&LC86G GNSS Protocol Specification vendored + indexed;
> 10-12 documentation cleanup
> pass — orphaned canon docs indexed below, remaining I2C-as-transport prose
> drift fixed — checklist now says ESP-NOW, glossary I2C entry rewritten,
> LEFT/RIGHT main-loop row fixed, right/
> tree line corrected; untracked duplicate `docs/archived/` copy deleted.
> Previous: 2026-10-10 independent re-audit findings closed — see ledger
> §10; ledger renamed `gameplan-aduit.md` → `gameplan-audit.md`; controller-node
> READMEs landed; readme tree/node-ID/SD-logging claims corrected. Program opened
> 2026-10-07 — game-plan + audit
> ledger indexed below; Phase 0 hygiene completed same day — converters-in-CI
> real, repo bloat untracked, first fully-green CI run build-smoke #30.
> Convention: bump this line
> on every documentation pass on a *core reference* doc (this index, the readme,
> CHANGELOG, QUICKSTART, and the top-level design docs). 2026-10-21: rollout COMPLETE — every
> `docs/*.md`, `wiki/*.md`, and node README now carries a dated header; stamped "content
> unchanged" on files this pass did not otherwise change.

---

## Table of Contents

1. [What is OpenDash?](#what-is-opendash)
2. [Hardware Inventory](#hardware-inventory)
3. [Repository Map](#repository-map)
4. [Documentation Index](#documentation-index)
5. [Common Library Reference](#common-library-reference)
6. [Display Node Architecture](#display-node-architecture)
7. [Inter-Node Protocol (ESP-NOW)](#inter-node-protocol-esp-now)
8. [Data Points (Sensor Legend)](#data-points-sensor-legend)
9. [Unit Conversion System](#unit-conversion-system)
10. [Font System](#font-system)
11. [Image / Asset Pipeline](#image--asset-pipeline)
12. [Flash Partitioning](#flash-partitioning)
13. [NVS (Non-Volatile Storage) Namespaces](#nvs-non-volatile-storage-namespaces)
14. [FreeRTOS Tasks & Threading](#freertos-tasks--threading)
15. [Build System](#build-system)
16. [Glossary](#glossary)

---

## What is OpenDash?

OpenDash is a modular racecar dashboard and vehicle-control system. Display
nodes and headless controller nodes exchange real-time engine, GPS, IMU, and
battery data over ESP-NOW (the I2C-era node IDs survive only as logical node
types in the protocol).

| Component | Role |
|---|---|
| **Center** | 4.3" main dash — ESP-NOW master, data aggregator, layout/boost authoring |
| **Left** | 2.8" round gauge pod — sole MD UART ingest, oil pressure/temp |
| **Right** | 2.8" round gauge pod — boost/AFR, IMU rollover votes |
| **GPS** | 1.75" AMOLED — GNSS + IMU + SD logging |

All nodes run **ESP-IDF v6.1** with **LVGL 9.2** for display rendering.
Shared code lives in `common/`.

---

## Hardware Inventory

| Node | Board | Display | Resolution | Controller | MCU |
|---|---|---|---|---|---|
| Center | Waveshare ESP32-S3-Touch-LCD-4.3 | 4.3" IPS | 800×480 | ST7262 RGB | ESP32-S3 |
| Left | Waveshare ESP32-S3-Touch-LCD-2.8C | 2.8" Round IPS | 480×480 | ST7701S + TCA9554 | ESP32-S3 |
| Right | Waveshare ESP32-S3-Touch-LCD-2.8C | 2.8" Round IPS | 480×480 | ST7701S + TCA9554 | ESP32-S3 |
| GPS | Waveshare ESP32-S3-Touch-AMOLED-1.75 | 1.75" Round AMOLED | 466×466 | CO5300 | ESP32-S3 |

All boards: 16 MB Flash, 8 MB PSRAM (Octal).

For detailed pin mappings, wiring, and IO expander usage see:
- [`docs/hardware.md`](docs/hardware.md) — all four nodes
- [`left/README.md`](left/README.md) — Left/Right pin tables
- [`gps/README.md`](gps/README.md) — GPS + IMU + GNSS wiring

---

## Repository Map

```
opendash/
│
├── PROJECT_INDEX.md            ★ YOU ARE HERE — master glossary & index
├── readme.md                   Landing page & quick links
├── QUICKSTART.md               5-minute getting-started guide
├── CHANGELOG.md                Version history
│
├── docs/                       ── Detailed Design Docs ──────────────────
│   ├── architecture.md         System architecture & data flow diagrams
│   ├── hardware.md             Hardware specs, pin maps, wiring
│   ├── espnow-protocol.md      ESP-NOW frame, opcodes, priority channels
│   ├── data-points.md          Data point IDs (0x0100–0x0500) with units
│   ├── setup-guide.md          Dev environment setup (ESP-IDF, toolchains)
│   ├── vscode-setup.md         VS Code workspace configuration
│   ├── FONTS_QUICK_START.md    Adding custom fonts (quick reference)
│   ├── FONT_SYSTEM_IMPLEMENTATION.md   Font pipeline internals
│   └── font-system-testing.md  Testing the font conversion system
│
├── common/                     ── Shared Component Library ──────────────
│   ├── include/                Public C headers (10 files)
│   │   ├── opendash_common.h           Node types, version, errors
│   │   ├── opendash_data_model.h       Data point IDs & registry
│   │   ├── opendash_protocol.h         ESP-NOW message format & opcodes
│   │   ├── opendash_display_config.h   Layout struct, unit enums, NVS API
│   │   ├── opendash_ui_styles.h        Colors, style helpers, unit converters
│   │   ├── opendash_fonts.h            Font size enum, set_font() helpers
│   │   ├── opendash_odometer.h         Odometer + trip meter structs, NVS
│   │   ├── opendash_obd2.h             OBD2 PID definitions
│   │   ├── opendash_checklist.h        Pre-flight checklist system
│   │   └── opendash_wifi_ble.h         WiFi/BLE management API
│   ├── src/                    Implementations (.c files)
│   │   ├── opendash_data_model.c
│   │   ├── opendash_display_config.c
│   │   ├── opendash_protocol.c
│   │   ├── opendash_odometer.c
│   │   └── opendash_checklist.c
│   ├── fonts/                  Font build pipeline
│   │   ├── ttf/                Source TrueType files
│   │   ├── font_config.json    Font sizes & default selection
│   │   ├── convert_fonts.py    TTF → LVGL C array converter
│   │   └── README.md           Font system documentation
│   └── images/                 Image build pipeline
│       ├── source/             Source PNGs per display
│       ├── convert_images.py   PNG → LVGL C array converter
│       └── README.md           Image system documentation
│
├── center/                     ── Center Display Project ────────────────
│   ├── main/
│   │   ├── main.c              Entry point, ESP-NOW master boot, OBD2/CAN
│   │   ├── display_init.c/h    ST7262 RGB panel, touch, LVGL init
│   │   └── ui_manager.c/h      Multi-screen UI (ENGINE, GPS, custom modes)
│   ├── partitions.csv          Flash partition table
│   ├── sdkconfig      Build config
│   └── README.md               Center-specific documentation
│
├── left/                       ── Left Gauge Pod ────────────────────────
│   ├── main/
│   │   ├── main.c              Entry, ESP-NOW slave (node LEFT), odometer, main loop
│   │   ├── display_init.c/h    ST7701S 3-wire SPI + RGB, TCA9554, boot button
│   │   └── ui_manager.c/h      Round gauge UI (arc, primary, secondary, odo)
│   ├── partitions.csv          Custom partition table (2MB app partitions)
│   ├── display.ini             Legacy pin reference
│   ├── sdkconfig      Build config
│   └── README.md               Left pod documentation
│
├── right/                      ── Right Gauge Pod ───────────────────────
│   └── (same structure and pin map as left/ — identical hardware; the only
│        difference is the logical node ID: 2 / OPENDASH_NODE_RIGHT)
│
├── pod1/                       ── Pod 1 Display Unit ───────────────────
│   ├── main/
│   │   ├── main.c              Entry, ESP-NOW slave (node POD1), display, IMU
│   │   ├── display_init.c/h    CO5300 AMOLED init
│   │   ├── ui_manager.c/h      Display UI
│   │   ├── imu_handler.c/h     QMI8658 IMU driver
│   │   └── assets/             Converted images (C arrays)
│   ├── CMakeLists.txt
│   ├── sdkconfig
│   └── README.md               Pod 1 documentation
│
├── pod2/                       ── Pod 2 Display Unit ───────────────────
│   ├── main/
│   │   ├── main.c              Entry, ESP-NOW slave (node POD2), display, IMU
│   │   ├── display_init.c/h    CO5300 AMOLED init
│   │   ├── ui_manager.c/h      Display UI
│   │   ├── imu_handler.c/h     QMI8658 IMU driver
│   │   └── assets/             Converted images (C arrays)
│   ├── CMakeLists.txt
│   ├── sdkconfig
│   └── README.md               Pod 2 documentation
│
├── gps/                        ── GPS / Telemetry Unit ──────────────────
│   ├── main/
│   │   ├── main.c              Entry, ESP-NOW slave (node GPS)
│   │   ├── display_init.c/h    CO5300 AMOLED init
│   │   ├── ui_manager.c/h      AMOLED gauge UI
│   │   ├── gps_handler.c/h     LC76G GPS I2C driver (v16k-port PRODUCTION — data path)
│   │   ├── uart_bridge.c/h     LC76G native-UART PAIR command path (iteration-9 — ACTIVE)
│   │   ├── imu_handler.c/h     QMI8658 accelerometer + gyro
│   │   └── parachute.c/h       Gyro-triggered parachute deployment
│   ├── sdkconfig
│   ├── INTENSIVE_TODO.md       Detailed phased build TODO (partially archived)
│   └── README.md               GPS unit documentation (I2C data path + UART command path)
│
├── wiki/                       ── Authoritative Reference Docs ─────────
│   ├── LC76G-I2C-GPS-Driver-Guide.md   read-path reference (v2.0.0); module
│   │       command set now canonically documented by the vendored vendor spec
│   │       (docs/p1185254-…GNSS_Protocol_Specification…pdf)
│   └── LC76G-10Hz-Spec-Breakout.md     10 Hz logging specs
│
├── build/                      Top-level CMake output (generated)
├── .claude/                    AI agent configuration
├── check_deps.sh               Verify build dependencies
├── push_*.sh                   Git branch push helpers
└── opendash.code-workspace     VS Code multi-root workspace file
```

---

## Documentation Index

Every documentation file in the project, grouped by purpose.

### Getting Started (Read First)

| Document | What You'll Learn |
|---|---|
| [**readme.md**](readme.md) | Project overview, feature list, quick links |
| [**QUICKSTART.md**](QUICKSTART.md) | 5-minute hardware + software setup |
| [**QUICK_REFERENCE.md**](QUICK_REFERENCE.md) | Center warning-box + multi-screen API quick reference (verified against `ui_manager.h`) |
| [**BUILD_DEPENDENCIES.md**](BUILD_DEPENDENCIES.md) | Install ESP-IDF, Node.js, Python, ImageMagick |
| [**docs/setup-guide.md**](docs/setup-guide.md) | Full dev environment setup walkthrough |
| [**docs/vscode-setup.md**](docs/vscode-setup.md) | VS Code workspace, build, flash, monitor config |
| [**agent/opendash.agent.md**](agent/opendash.agent.md) | **AI-agent / contributor playbook** (canonical) — critical rules, architecture primer, task workflow |
| [**agent/opendash.instructions.md**](agent/opendash.instructions.md) | Editor auto-load instructions — defers to the canonical playbook above |
| [**docs/A_PLUS_GAMEPLAN.md**](docs/A_PLUS_GAMEPLAN.md) | Roadmap-to-A+ program master game-plan (Phases P0–P6, decisions D1–D7, risk register) |
| [**docs/gameplan-audit.md**](docs/gameplan-audit.md) | Live audit ledger for the game-plan — per-claim verdicts, corrected numbers, append-only change log |

### Architecture & Design

| Document | What You'll Learn |
|---|---|
| [**docs/architecture.md**](docs/architecture.md) | System block diagram, node roles, software layers |
| [**docs/hardware.md**](docs/hardware.md) | Board specs, pin mappings, wiring for all 4 nodes |
| [**docs/espnow-protocol.md**](docs/espnow-protocol.md) | ESP-NOW frame format, opcode map, priority channels |
| [**docs/POLICY_GATE.md**](docs/POLICY_GATE.md) | **Roster policy-gate spec (P1.3) — RATIFIED (D4 rulings) and WIRED into MOS/center firmware: gate table, MOS-local fusion, center-pushed roster enrollment, PERSIST_ARM opt-in; center switch-panel + START ENGINE sequencer UI LANDED (NVS channel registry, boot-to-panel routing, declarative steps); bench proof still owed** |
| [**docs/data-points.md**](docs/data-points.md) | All data point IDs (engine, GPS, IMU, BMS, system) |
| [**DISPLAY_SYNCHRONIZATION.md**](DISPLAY_SYNCHRONIZATION.md) | How shared code stays in sync across nodes |

### Per-Node Guides

| Document | What You'll Learn |
|---|---|
| [**center/README.md**](center/README.md) | Center display: multi-screen UI, display modes, CAN |
| [**left/README.md**](left/README.md) | Left gauge: pin map, init sequence, build, UI layout |
| [**right/README.md**](right/README.md) | Right gauge: same as left, node id 2 |
| [`pod1/README.md`](pod1/README.md) | Pod 1 display + safety-deployment unit (CO5300 AMOLED, QMI8658 IMU votes) |
| [`pod2/README.md`](pod2/README.md) | Pod 2 display + safety-deployment unit (same hardware as pod1) |
| [`left-right/README.md`](left-right/README.md) | **[LEGACY]** unified pre-split pod firmware — superseded by `left/` + `right/`; historical reference only |
| [`mos-4ch-a/README.md`](mos-4ch-a/README.md) / [`mos-4ch-b/README.md`](mos-4ch-b/README.md) | MOS FET controllers (nodes 16/17): roster gate LIVE, parachute actuator host, boost PWM channel |
| [`relay-4ch-hd/README.md`](relay-4ch-hd/README.md) / [`relay-8ch-a/README.md`](relay-8ch-a/README.md) / [`relay-8ch-b/README.md`](relay-8ch-b/README.md) | Relay controllers (nodes 13/14/15): silent-slave relay control, pre-P1.3 center-latch trust (gate rewrite pending) |
| [**gps/README.md**](gps/README.md) | GPS unit: LC76G I2C CASIC, IMU, AMOLED |
| [**gps/INTENSIVE_TODO.md**](gps/INTENSIVE_TODO.md) | Phased build plan for GPS firmware (partially archived) |

### GPS / GNSS Reference (unit ACTIVE — 10 Hz since 2026-10-19 surgery)

| Document | What You'll Learn |
|---|---|
| [**GPS-LC76G-POSTMORTEM.md**](wiki/GPS-LC76G-POSTMORTEM.md) | **FULL GPS HISTORY, §12 = THE REVERSAL:** owner hand-wired module native UART (TXD→GPIO18, RXD→GPIO17); iteration-8 uart_bridge closed the PAIR loop live → `$PAIR050,100` → measured ≈10 Hz. Engine always answered PAIR@115200; only the I2C bridge was read-only. Read before touching `gps/` |
| [**Quectel LC76G GNSS Protocol Specification V1.0.0 (PDF)**](docs/p1185254-Quectel_LC26G&LC76G&LC86G_GNSS_Protocol_Specification_V1.0.0_Preliminary.pdf) | **★ VENDOR GROUND TRUTH** — the module's real command set (PAIR001 ACK / 002–007 power+start / 050–051 fix rate / 062–063 sentence rates / 066 search mode / 382 sleep-lock / 513 NVRAM save); serial-layer spec, defines no I2C transport |
| [**wiki/LC76G-I2C-GPS-Driver-Guide.md**](wiki/LC76G-I2C-GPS-Driver-Guide.md) | CASIC-over-I2C driver reference (0x50 W / 0x54 R / 0x58 DWR) for the local GNSS chip |
| [**wiki/LC76G-10Hz-Spec-Breakout.md**](wiki/LC76G-10Hz-Spec-Breakout.md) | The 10 Hz plan that was rejected, and the math showing why |
| [**wiki/gps-driver-debugging-v16.md**](wiki/gps-driver-debugging-v16.md) | Debug log for the v15M→v16 driver work |
| [**wiki/gps-unit.md**](wiki/gps-unit.md) | GPS unit board overview |
| [**wiki/waveshare-1.75-opendash-conversion.md**](wiki/waveshare-1.75-opendash-conversion.md) | AMOLED-1.75 board bring-up |

### Subsystem References

| Document | What You'll Learn |
|---|---|
| [**wiki/system-overview.md**](wiki/system-overview.md) | Whole-system orientation for a new contributor |
| [**docs/relay-espnow-protocol.md**](docs/relay-espnow-protocol.md) | Silent-slave relay/MOS nodes, mask format, boot-into-selftest bug |
| [**DATAFLOW.md**](DATAFLOW.md) | **End-to-end message journey: sensor → LEFT ingest → Center fan-out → pods (the data-path canon)** |
| [**FEATURES_AND_SENSORS.md**](FEATURES_AND_SENSORS.md) | Live/planned sensor sources and feature status matrix |
| [**UART_CONNECTION.md**](UART_CONNECTION.md) | MultiDisplay ECU UART/HC-05 link into LEFT (the sole wired sensor ingest) |
| [**boost-controller-opendash.md**](boost-controller-opendash.md) | Boost controller subsystem master doc (GPL-lineage flag — clean-room rewrite gates v1.0.0) |
| [**PER_NODE_DISPLAY_CONFIG_SPEC.md**](PER_NODE_DISPLAY_CONFIG_SPEC.md) | Per-node display/layout config spec (shipped design) |
| [**docs/rgb_lcd.rst**](docs/rgb_lcd.rst) | **Vendored vendor doc** — verbatim copy of the ESP-IDF "RGB Interfaced LCD" API page (frame-buffer/bounce-buffer modes); the exact `esp_lcd_rgb_panel` API every RGB display node's `display_init.c` drives. Upstream: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/lcd.html — content not edited; re-verify against upstream before quoting |
| [**wiki/relay-mos-controllers.md**](wiki/relay-mos-controllers.md) | Relay + MOS FET board behavior |
| [**wiki/boost-controller.md**](wiki/boost-controller.md) | N75 boost subsystem |
| [**wiki/safety-deployment-system.md**](wiki/safety-deployment-system.md) | Parachute/rollover deployment subsystem |
| [**docs/safety-deployment-test-checklist.md**](docs/safety-deployment-test-checklist.md) | **Bench/track verification checklist for the deployment subsystem — run it before trusting a live-squib circuit** |
| [**wiki/warning-system.md**](wiki/warning-system.md) | Alarm / warning routing |
| [**wiki/obd2-integration.md**](wiki/obd2-integration.md) | CAN + UART OBD2 intake |
| [**wiki/vesc-integration.md**](wiki/vesc-integration.md) | VESC ESC intake (planned) |
| [**wiki/ota-bluetooth.md**](wiki/ota-bluetooth.md) | BLE OTA design |
| [**BLE_OTA.md**](BLE_OTA.md) | BLE OTA architecture & root-cause reference (fleet-wide OTA state machine) |
| [**BLUETOOTH_PAIRING.md**](BLUETOOTH_PAIRING.md) | BLE pairing/bonding design behind `ENTER_BT_OTA` |
| [**wiki/ota-android-plan.md**](wiki/ota-android-plan.md) | Android OTA sender plan |
| [**wiki/data-intake-formats.md**](wiki/data-intake-formats.md) | Per-protocol payload framing |
| [**wiki/device-identity-serial-numbers.md**](wiki/device-identity-serial-numbers.md) | Serial-number/identity design |
| [**docs/center-display-guide.md**](docs/center-display-guide.md) | Center display guide |
| [**docs/LAP_TRACKING_PLAN.md**](docs/LAP_TRACKING_PLAN.md) | Lap/sector timing plan |
| [**wiki/POD3-CONVERSION-PLAN.md**](wiki/POD3-CONVERSION-PLAN.md) | Pod 3 bring-up plan |

### Asset Pipelines

| Document | What You'll Learn |
|---|---|
| [**common/fonts/README.md**](common/fonts/README.md) | Font management: TTF → LVGL C conversion pipeline |
| [**docs/FONTS_QUICK_START.md**](docs/FONTS_QUICK_START.md) | Quick guide to adding custom fonts |
| [**docs/FONT_SYSTEM_IMPLEMENTATION.md**](docs/FONT_SYSTEM_IMPLEMENTATION.md) | Font system internals and auto-conversion |
| [**docs/font-system-testing.md**](docs/font-system-testing.md) | Testing the font converter |
| [**common/images/README.md**](common/images/README.md) | Image pipeline: backgrounds, per-pod images |
| [**common/images/source/README.md**](common/images/source/README.md) | Where to place source images |

### Troubleshooting & History

| Document | What You'll Learn |
|---|---|
| [**docs/history/COMPILE_ERRORS_RESOLUTION.md**](docs/history/COMPILE_ERRORS_RESOLUTION.md) | Common compile error fixes |
| [**docs/history/FONT_ISSUE_INVESTIGATION.md**](docs/history/FONT_ISSUE_INVESTIGATION.md) | Font include path debugging |
| [**docs/history/RESOLUTION_SUMMARY.md**](docs/history/RESOLUTION_SUMMARY.md) | Auto-gen font/lib compile-error resolutions |
| [**SCREEN_ENHANCEMENTS.md**](SCREEN_ENHANCEMENTS.md) | Center display multi-screen + warning boxes |
| [**TEARING.md**](TEARING.md) | Center RGB tearing investigation — CLOSED (residual shimmer is physical) |
| [**docs/history/IMPLEMENTATION_COMPLETE.md**](docs/history/IMPLEMENTATION_COMPLETE.md) | Status: center alignment + auto font conversion |
| [**docs/history/IMPLEMENTATION_SUMMARY.md**](docs/history/IMPLEMENTATION_SUMMARY.md) | All implementation work summary |
| [**CHANGELOG.md**](CHANGELOG.md) | Version history |
| [**docs/history/**](docs/history/) | Superseded diagnosis/assessment docs (retained as history, not canon) |
| [**test/**](test/README.md) | Host unit-test + fuzz harness (Unity/ctest) for codec, data model, health, parachute, roster, MD parser; coverage-instrumented in CI |
| [**scripts/coverage_gate.sh**](scripts/coverage_gate.sh) | Per-file line-coverage floors (ratchet-up-only) enforced in the CI unit-tests job |
| [**scripts/check_docs.sh**](scripts/check_docs.sh) | docs-lint enforced in CI (links, license headers, pod drift) |
| [**wiki/pod1-pod2.md**](wiki/pod1-pod2.md) | Pod 1 and Pod 2 documentation |

---

## Common Library Reference

Every shared header in `common/include/` and what it provides.

### `opendash_common.h` — Core Types & Version

| Symbol | Type | Description |
|---|---|---|
| `OPENDASH_VERSION_STR` | `#define` | Version string (`"0.1.0"`) |
| `opendash_node_t` | `enum` | Node types: `CENTER`, `LEFT`, `RIGHT`, `GPS`, `POD1`–`POD8` |
| `OPENDASH_NODE_IS_POD(n)` | `macro` | Returns true for pod-type nodes |
| `OPENDASH_MAX_SECTIONS` | `#define` | Max configurable screen sections (8) |
| `opendash_section_config_t` | `struct` | Per-section config (data point, display mode, alarms) |
| `opendash_alarm_config_t` | `struct` | Alarm thresholds (low, high, level) |
| `opendash_err_t` | `enum` | Error codes: `OK`, `ERR_INVALID_ARG`, `ERR_NVS`, etc. |

### `opendash_data_model.h` — Data Point Registry

Defines 16-bit IDs for every displayable value. Grouped by category:

| Range | Category | Examples |
|---|---|---|
| `0x0100`–`0x01FF` | Engine / OBD2 | RPM, speed, coolant, boost, oil, AFR, EGT |
| `0x0200`–`0x02FF` | GPS / Navigation | GPS speed, heading, lat/lon, lap time, delta |
| `0x0300`–`0x03FF` | IMU / Motion | G-force (3-axis), yaw/pitch/roll rate/angle |
| `0x0400`–`0x04FF` | Battery / BMS | Pack V/A, SOC, cell voltages, temp |
| `0x0500`–`0x05FF` | System | CPU temp, free heap, WiFi RSSI, uptime |

Full table: [`docs/data-points.md`](docs/data-points.md)

### `opendash_protocol.h` — Inter-Node Message Format (carried over ESP-NOW)

| Field | Size | Description |
|---|---|---|
| SYNC | 1 B | Always `0xAA` |
| CMD | 1 B | Command ID |
| LENGTH | 1 B | Payload length (0–248) |
| PAYLOAD | 0–248 B | Command-specific data |
| CHECKSUM | 1 B | XOR of all preceding bytes |

Key commands: `SET_DATA_POINT (0x01)`, `SET_SCREEN_LAYOUT (0x02)`,
`SET_ALARM (0x03)`, `SET_BRIGHTNESS (0x04)`, `REQUEST_DATA (0x06)`,
`SYSTEM (0x07)`.

Full protocol: [`docs/espnow-protocol.md`](docs/espnow-protocol.md)

### `opendash_display_config.h` — Layout & Unit Configuration

| Symbol | Type | Description |
|---|---|---|
| `OPENDASH_NVS_NAMESPACE` | `#define` | NVS namespace: `"od_config"` |
| `opendash_temp_unit_t` | `enum` | `CELSIUS`, `FAHRENHEIT` |
| `opendash_speed_unit_t` | `enum` | `KMH`, `MPH` |
| `opendash_pressure_unit_t` | `enum` | `KPA`, `BAR`, `PSI` |
| `opendash_distance_unit_t` | `enum` | `KM`, `MI` |
| `opendash_display_layout_t` | `struct` | Full layout: sections[], brightness, theme, all unit prefs |
| `opendash_config_load()` | `func` | Load layout from NVS (uses defaults on first boot) |
| `opendash_config_save()` | `func` | Persist layout to NVS |
| `opendash_config_reset_defaults()` | `func` | Reset to node-appropriate factory defaults |

### `opendash_ui_styles.h` — Colors, Style Helpers, Unit Converters

**Color Palette:**

| Constant | Hex | Use |
|---|---|---|
| `COLOR_TEXT_PRIMARY` | `0xFFFFFF` | Main text (white) |
| `COLOR_TEXT_SECONDARY` | `0xAAAAAA` | Labels (light gray) |
| `COLOR_TEXT_OUTLINE` | `0x000000` | Text outline (black) |
| `COLOR_WARNING_BOX_RED` | `0xFF0000` | Critical warning flash |
| `COLOR_WARNING_BOX_ORANGE` | `0xFF6600` | Caution warning flash |
| `COLOR_OK` | `0x00FF00` | System OK (green) |
| `COLOR_CAUTION` | `0xFFAA00` | Caution state (orange) |

**Unit conversion functions** (all `static inline`):

| Function | Input → Output |
|---|---|
| `opendash_convert_temp(°C, unit)` | °C → °C or °F |
| `opendash_convert_speed(km/h, unit)` | km/h → km/h or MPH |
| `opendash_convert_pressure(kPa, unit)` | kPa → kPa, BAR, or PSI |
| `opendash_convert_distance(km, unit)` | km → km or mi |

### `opendash_fonts.h` — Font Size Enum

| Size Enum | Pixels | Typical Use |
|---|---|---|
| `OPENDASH_FONT_SIZE_SMALL` | 14 px | Fine print, status indicators |
| `OPENDASH_FONT_SIZE_MEDIUM` | 18 px | Labels ("BOOST", "OIL TEMP"), unit suffixes |
| `OPENDASH_FONT_SIZE_LARGE` | 32 px | Secondary values |
| `OPENDASH_FONT_SIZE_XLARGE` | 64 px | Primary values in secondary box |
| `OPENDASH_FONT_SIZE_XXLARGE` | 96 px | Primary gauge value (center of arc) |
| `OPENDASH_FONT_SIZE_XXXLARGE` | 128 px | Maximum size (headline use) |

Fonts are auto-converted from TTF at build time.  See `common/fonts/font_config.json` for active fonts and `common/fonts/convert_fonts.py` for the conversion pipeline.

### `opendash_odometer.h` — Odometer & Trip Meter

| Symbol | Description |
|---|---|
| `ODOMETER_NVS_NAMESPACE` | `"od_odo"` — separate NVS namespace |
| `ODOMETER_NVS_SAVE_INTERVAL_M` | Save to NVS every 100 m to reduce wear |
| `opendash_odometer_mode_t` | `TOTAL` or `TRIP_A` display mode |
| `opendash_odometer_t` | Struct: `total_m`, `trip_a_m`, `trip_b_m`, `speed_kmh`, `mode` |
| `opendash_odometer_init()` | Load last values from NVS |
| `odometer_accumulate()` | Add distance based on `speed × dt` |
| `odometer_reset_trip()` | Reset trip A or B |

### `opendash_obd2.h` — OBD2 PID Definitions

Standard OBD2 PID constants and helper macros for CAN frame encoding/decoding.

### `opendash_checklist.h` — Pre-Flight Checklist

Configurable task lists shared fleet-wide over ESP-NOW (`CHECKLIST_UPDATE 0x05`
from Center; items echo back via `CHECKLIST_STATUS 0x83`).  Items are
touch-confirmable on any display.

### `opendash_wifi_ble.h` — Wireless Management

WiFi and BLE API for OTA updates, data sync, and companion app connectivity.

---

## Display Node Architecture

Every display project (`center/`, `left/`, `right/`, `gps/`) follows the same
three-file pattern:

```
main/
├── main.c           Entry point, ESP-NOW comm, data loop, odometer
├── display_init.c   Hardware: LCD controller, touch, LVGL init
├── display_init.h   Pin defines, public init/lock API
├── ui_manager.c     LVGL screen creation, widgets, updates
└── ui_manager.h     Public UI API (init, update, warning, navigate)
```

### Left/Right Gauge Pod — Multi-Page Gauge System

All gauge pages share a single set of LVGL widgets. On page switch, labels,
unit suffixes, and arc range are swapped instantly (no create/destroy).

Default pages (configurable via `s_gauge_pages[]` in `ui_manager.c`):

| Screen | Primary (Arc) | Secondary (Box) | Features |
|---|---|---|---|
| Page 0 | OIL PRESS (0–700 kPa) | BOOST (kPa/PSI) | Pressure conversion |
| Page 1 | WATER TEMP (0–130°C) | SPEED (MPH/km/h) | Temp + speed conversion |
| Page 2 | RPM (0–8000) | AFR (:1) | **Shift-light blink** at >90% |
| Page 3 | ODOMETER | TRIP A | Distance conversion |

Up to `GAUGE_PAGE_MAX` (8) pages can be defined at compile time.

- **Min/Max tracking:** Each gauge page tracks session min/max of primary value,
  displayed as `MIN:xx  MAX:yy` below the reading.
- **Shift-light:** Pages with `shift_light=true` blink the arc color red/blue
  at 150ms intervals when the arc exceeds 90%.

**Screen switching:** Boot button on GPIO 0.  Press cycles through all pages.
Button is polled at 100 Hz with 50 ms debounce (see `display_init.c`).

### Communication Architecture

**⚠️ Important Note:** The original design intended to use I2C for inter-node communication, but due to hardware limitations and GPIO conflicts, the system was re-implemented to use ESP-NOW (WiFi peer-to-peer) for communication between nodes. This provides zero-wire communication with no GPIO conflicts and better reliability.

- **Center Display:** Acts as ESP-NOW master, broadcasting data to peripheral nodes
- **Peripheral Nodes (Left, Right, GPS):** Act as ESP-NOW slaves, receiving data and responding to commands
- **Communication:** All nodes use ESP-NOW for wireless communication with no physical I2C connections between nodes

### Left/Right Gauge — UI Geometry (480×480 Round Display)

```
                    480 px
      ┌──────────────────────────────┐
     ╱                                ╲
    │     ┌─── Arc (270° sweep) ────┐  │
    │     │  ARC_SIZE: 450px         │  │
    │     │  Width: 45px             │  │   ARC_WIDTH = 45px
    │     │  Outline: +5px symmetric │  │   ARC_OUTLINE_EXTRA = 5px
    │     │  (same bbox, wider width)│  │   Outline arc total = 55px
    │     │                          │  │
    │     │   ┏━━ Primary Value ━━┓  │  │   XXLARGE (96px) font
    │     │   ┃    OIL PRESS      ┃  │  │   Centered in display
    │     │   ┃      47.2         ┃  │  │
    │     │   ┃  MIN:32  MAX:68   ┃  │  │   Session min/max tracking
    │     │   ┗━━━━━━━━━━━━━━━━━━┛  │  │
    │     │                          │  │
    │     └──────────┐  ┌────────────┘  │
    │      ┌──────────────────────┐     │
    │      │ BOOST          ← label│     │   ┌─ SECONDARY BOX ─────────┐
    │      │       14.7      ← val │     │   │ W=200  H=100  Y=+150   │
    │      │              kPa ← unit│     │   │ Label: TOP_LEFT  MED   │
    │      └──────────────────────┘     │   │ Value: CENTER     XLARGE│
     ╲                                ╱     │ Unit:  BOT_RIGHT  MED   │
      └──────────────────────────────┘      └──────────────────────────┘
```

Key layout constants (defined in `ui_manager.c`):

| Constant | Value | Description |
|---|---|---|
| `ARC_SIZE` | 450 px | Bounding box for BOTH arcs (symmetric outline) |
| `ARC_WIDTH` | 45 px | Drawing width of main arc |
| `ARC_OUTLINE_EXTRA` | 5 px | Extra width for outline arc (each side) |
| `ARC_SWEEP_DEG` | 270° | Arc sweep angle |
| `ARC_ROTATION_DEG` | 135° | Arc start angle (gap at bottom) |
| `SECONDARY_BOX_W` | 200 px | Secondary info box width |
| `SECONDARY_BOX_H` | 100 px | Secondary info box height |
| `SECONDARY_BOX_Y` | +150 | Y offset from center (in arc gap) |
| `SECONDARY_BOX_RADIUS` | 8 px | Corner radius |

### Left/Right Gauge + Center — Display Rotation (dash-mount orientation)

The left/right 2.8" round pods (ST7701S, 480×480, `LV_DISPLAY_RENDER_MODE_DIRECT`)
mount at an oblique dash angle; the 4.3" center cluster (ST7262, 800×480) mounts
**upside-down**. All three rotate their content **in software** — the panels are
fixed glass that can't physically re-orient — but the two mechanisms differ:

- **Left / Right** — arbitrary oblique angle. LVGL's object transform **hung the
  render pipeline** on the ST7701S (splash freeze + IDLE1 task-WDT), so they rotate
  in the **LVGL flush path**: LVGL renders the unrotated frame into `s_logical_fb`
  and `lvgl_flush_cb()` inverse-rotates it into `s_panel_fb` via
  `rotate_frame_rgb565()` (integer q15, nearest-neighbor). `num_fbs = 1`;
  `display_apply_rotation()` is now a **no-op**. Angles tuned per-pod on the bench:
  left **220°**, right **120°**. This mirrors the working GPS node's 90° transpose
  (`gps/main/display_init.c`).
- **Center** — 180°. The object transform **works** here (and the native API breaks
  the DIRECT-mode + double-FB flush → blank panel), so it keeps the **LVGL object
  transform** via `display_apply_rotation(screen, 180)` in `ui_manager_init()` +
  the splash. Unchanged by the left/right flush-path fix.

LVGL's native `lv_display_set_rotation()` only supports 0/90/180/270° and doesn't
work on these DIRECT-mode drivers — don't "simplify" to it.

| Item | Left / Right | Center |
|---|---|---|
| **Angle** | **220°** (left) / **120°** (right) — oblique, tuned on the bench | **180°** (upside-down mount) |
| **Mechanism** | Flush-path inverse rotation in `lvgl_flush_cb()` (`rotate_frame_rgb565()`); `num_fbs = 1`; `s_logical_fb` → `s_panel_fb` | LVGL object transform on the screen root |
| **Angle source** | `DISPLAY_ROTATION_DEG` in `left/main/display_init.h` (220) / `right/main/display_init.h` (120) | `DISPLAY_ROTATION_DEG` in `center/main/display_init.h` (180) |
| **API** | `display_apply_rotation(screen, deg)` — **no-op** (rotation happens in the flush path) | `display_apply_rotation(screen, deg)` — object transform |
| **Applied at** | Every LVGL refresh (per-frame in the flush cb → covers gauge, odo, splash, BLE-OTA) | `ui_manager_init()` **and** `show_splash_screen()` (`center/main/main.c`) |
| **Tuning** | `idf.py build -DDISPLAY_ROTATION_DEG=<deg>` (0 = off) | `idf.py build -DDISPLAY_ROTATION_DEG=<deg>` (0 = off) |
| **Caveats** | Touch input not inverse-rotated (cycle via BOOT button) | Touch input not inverse-rotated (cycle via BOOT button) |

Detail + rationale: [`left/README.md`](left/README.md) · [`right/README.md`](right/README.md) · [`center/README.md`](center/README.md) — §"Display Rotation".

### Warning System

Any node can trigger a warning overlay:

```c
ui_manager_warning_trigger(OPENDASH_WARNING_CRITICAL, "LOW OIL", 500);
ui_manager_warning_clear();
```

| Level | Color | Flash Rate |
|---|---|---|
| `OPENDASH_WARNING_CAUTION` | Orange (`0xFF6600`) | Configurable ms |
| `OPENDASH_WARNING_CRITICAL` | Red (`0xFF0000`) | Configurable ms |

---

## Inter-Node Protocol (ESP-NOW)

> There is **no wired inter-node bus**. Nodes are separate boards with no
> shared signal; all node-to-node traffic is ESP-NOW. I2C exists only as a
> local peripheral bus inside one enclosure (touch, RTC, IO expander, IMU).

Nodes are addressed by **logical node ID**, not bus address. Center keeps a
persistent MAC↔node-ID peer table. The node ID is *not* a fixed wire field:
it rides inside specific payloads (first byte of `STATUS_REPORT 0x82`,
target byte of `SET_RELAY 0x08`), and the frame's sender MAC identifies the
node on the wire.

```
                 ┌───────────┐
  LEFT (id 1) ◄──┤  CENTER   ├─► RIGHT (id 2)
  POD1-8 (5-12)  │  (id 0)   │
  BMS    (id 4)  └───────────┘
  RELAY/MOS(13-17)   all ESP-NOW, channel 1
```

- **Transport:** ESP-NOW, Wi-Fi channel 1, no hopping, no wired inter-node link
- **Frame:** `[0xAA][CMD][LEN][PAYLOAD 0-248B][XOR_CHECKSUM]` — 3-byte header;
  sender identity = source MAC; node id travels inside payloads that carry it
- **Topology:** peer-to-peer star around Center; Center is the logical master
- **No polling:** slaves push on change; offline is inferred from data absence
  (`node_health`), not from a missed poll
- **Local I2C only:** each pod runs a single peripheral controller, port num 0,
  SDA=15 / SCL=7, 400 kHz, serving that board's touch controller and IO expander

Full protocol: [`docs/espnow-protocol.md`](docs/espnow-protocol.md) ·
channel routing: [`common/include/channel_management.h`](common/include/channel_management.h) ·
relay/MOS slaves: [`docs/relay-espnow-protocol.md`](docs/relay-espnow-protocol.md)

---

## Data Points (Sensor Legend)

Every displayable value has a unique 16-bit ID.  The UI renders whichever ID
is assigned to each screen section.

| ID | Name | Unit | Category |
|---|---|---|---|
| `0x0100` | RPM | rpm | Engine |
| `0x0101` | Vehicle Speed | km/h | Engine |
| `0x0102` | Coolant Temp | °C | Engine |
| `0x0106` | Boost Pressure | kPa | Engine |
| `0x0107` | Oil Temp | °C | Engine |
| `0x0108` | Oil Pressure | kPa | Engine |
| `0x010A` | AFR | ratio | Engine |
| `0x0200` | GPS Speed | km/h | GPS |
| `0x0208` | Lap Time | ms | GPS |
| `0x020A` | Lap Delta | ms | GPS |
| `0x0300` | G-Force Lateral | g | IMU |
| `0x0400` | Pack Voltage | V | BMS |
| `0x0402` | SOC | % | BMS |

*(Abbreviated — full table with all 60+ data points in [`docs/data-points.md`](docs/data-points.md))*

---

## Unit Conversion System

All internal values are stored in SI units.  Display conversion happens at
render time based on user preferences stored in `opendash_display_layout_t`.

| Measurement | Internal Unit | Options | Header |
|---|---|---|---|
| Temperature | °C | °C / °F | `opendash_display_config.h` |
| Speed | km/h | km/h / MPH | `opendash_display_config.h` |
| Pressure | kPa | kPa / BAR / PSI | `opendash_display_config.h` |
| Distance | km | km / mi | `opendash_display_config.h` |

Conversion functions are `static inline` in `opendash_ui_styles.h`:

```c
float displayed = opendash_convert_pressure(raw_kpa, layout->pressure_unit);
const char *suffix = opendash_pressure_unit_str(layout->pressure_unit);
```

User preferences persist in NVS (`"od_config"` namespace).

---

## Font System

**Pipeline:** TrueType (`.ttf`) → `lv_font_conv` (npm) → LVGL C arrays → compiled in

| Step | Tool / File | Description |
|---|---|---|
| 1. Source fonts | `common/fonts/ttf/*.ttf` | Drop TrueType files here |
| 2. Configuration | `common/fonts/font_config.json` | Sizes, glyphs, default flag |
| 3. Conversion | `common/fonts/convert_fonts.py` | Runs `lv_font_conv` |
| 4. Output | `common/fonts/output/` | Generated `.c` + auto `opendash_font_config.h` |
| 5. Usage | `opendash_set_font(label, SIZE)` | Apply font in UI code |

Six predefined sizes: 14, 18, 32, 64, 96, 128 px (SMALL → XXXLARGE).

Docs: [`common/fonts/README.md`](common/fonts/README.md) ·
[`docs/FONTS_QUICK_START.md`](docs/FONTS_QUICK_START.md)

---

## Image / Asset Pipeline

**Pipeline:** Source PNG → `convert_images.py` → LVGL C array → compiled in

| Step | Tool / File | Description |
|---|---|---|
| 1. Source images | `common/images/source/<node>/` | Per-node source PNGs |
| 2. Conversion | `common/images/convert_images.py` | Resize + convert to C arrays |
| 3. Output | `<node>/main/assets/` | Generated `.c` files included by build |
| 4. Usage | `lv_image_set_src(img, &background_left)` | Reference in UI code |

Supports per-pod images:  `source/left/`, `source/right/`, `source/pod1/`, etc.
Falls back to `source/leftright/` then `source/` if pod-specific image not found.

Docs: [`common/images/README.md`](common/images/README.md)

---

## Flash Partitioning

Left/Right pods use a custom partition table for 16 MB flash:

| Partition | Type | Offset | Size | Purpose |
|---|---|---|---|---|
| `nvs` | data | `0x9000` | 20 KB | Non-volatile key-value storage |
| `otadata` | data | `0xE000` | 8 KB | OTA boot state |
| `factory` | app | `0x10000` | **2 MB** | Factory firmware |
| `ota_0` | app | `0x210000` | **2 MB** | OTA slot 0 |
| `ota_1` | app | `0x410000` | **2 MB** | OTA slot 1 |
| `storage` | data | `0x611000` | ~10 MB | General storage |

2 MB app partitions accommodate ~1 MB background images compiled into firmware.
Current binary is ~1.05 MB (49% headroom).

File: `left/partitions.csv` , `right/partitions.csv`

---

## NVS (Non-Volatile Storage) Namespaces

| Namespace | Purpose | Key Examples |
|---|---|---|
| `"od_config"` | Display layout & unit preferences | sections[], brightness, pressure_unit |
| `"od_odo"` | Odometer persistence | total_m, trip_a_m, trip_b_m |

Odometer saves to NVS every 100 meters to minimize flash wear.

---

## FreeRTOS Tasks & Threading

### Left/Right Gauge Pods

| Task | Priority | Core | Rate | Description |
|---|---|---|---|---|
| `app_main` (main loop) | Default | 0 | 50 ms | ESP-NOW inbound data → odometer → UI update |
| `ui_task` (LVGL) | 5 | 1 | ~5 ms | `lv_timer_handler()` rendering |
| `button_read_task` | 3 | 0 | 10 ms | Boot button polling (GPIO 0, 50 ms debounce) |

**WDT note:** Odometer UI updates are rate-limited to every 1000 ms (20 × 50 ms
ticks) and guarded by `current_mode != DISPLAY_MODE_ODO` to prevent starving
IDLE0 when updating 10+ LVGL labels on a hidden screen.

### Center Display

| Task | Priority | Core | Description |
|---|---|---|---|
| `ch_control` | 6 | 0 | Control channel (commands) — highest |
| `ch_critical` | 5 | 0 | Critical channel |
| `espnow_dispatch` | 4 | 0 | Routes inbound frames into channel queues |
| `ch_medium` | 4 | 0 | Medium channel |
| `ch_low` | 3 | 1 | Low channel (off-cored to protect core 0) |

### GPS Unit (additional tasks)

| Task | Priority | Core | Description |
|---|---|---|---|
| `gps_task` | 5 | 0 | GNSS data reading + parsing |
| `imu_task` | 5 | 0 | QMI8658 accelerometer + gyroscope |
| `parachute_task` | **6** | 0 | Gyro-triggered safety — highest priority |

---

## Build System

### Dependencies

| Tool | Version | Purpose |
|---|---|---|
| ESP-IDF | v6.1+ (v6.1-dev tested) | Build framework, FreeRTOS, drivers |
| LVGL | 9.2 | Display rendering (managed component) |
| Node.js + npm | Any LTS | `lv_font_conv` for font conversion |
| Python 3 + Pillow | Any | `convert_images.py` for image conversion |
| ImageMagick | Any | Image resizing |

### Build Any Node

```bash
cd <node>/          # center, left, right, or gps
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

### VS Code

Open `opendash.code-workspace` → set target → build from ESP-IDF extension.
See [`docs/vscode-setup.md`](docs/vscode-setup.md).

### Verify Dependencies

```bash
./check_deps.sh
```

---

## Glossary

| Term | Definition |
|---|---|
| **Arc** | 270° circular gauge rendered by LVGL `lv_arc`. Shows primary sensor sweep with white outline. |
| **BMS** | Battery Management System. External rAtTrax node (`OPENDASH_NODE_BMS`, id 4), reached over ESP-NOW. |
| **Boot Button** | GPIO 0 button on ESP32-S3 boards. Used to cycle display modes (Gauge → Odo → ...). |
| **Center** | Main 4.3" dashboard display. ESP-NOW master; routes and aggregates all data. |
| **Common** | Shared C library at `common/`. Included by all four node projects. |
| **Data Point** | A single displayable value identified by a 16-bit ID (e.g., `0x0106` = Boost Pressure). |
| **Display Mode** | A screen layout (Gauge, Odometer, etc.) that the user can cycle through. |
| **ESP-IDF** | Espressif IoT Development Framework. The build system and RTOS for ESP32-S3. |
| **FreeRTOS** | Real-time OS bundled with ESP-IDF. Manages tasks, scheduling, WDT. |
| **GPS Node** | 1.75" AMOLED unit with LC76G GNSS + QMI8658 IMU. |
| **GT911** | Capacitive touch controller IC on the 2.8" display boards. |
| **I2C** | Inter-Integrated Circuit bus. **Local peripheral bus inside ONE enclosure only** (touch, RTC, IMU, IO expander, GNSS module) — never an inter-node transport; all node-to-node traffic is ESP-NOW. |
| **LEDC** | ESP32 LED Control peripheral. Used for backlight PWM. |
| **Left/Right** | The two 2.8" round gauge pods flanking the center display. |
| **LVGL** | Light and Versatile Graphics Library (v9.2). Renders all UI elements. |
| **NVS** | Non-Volatile Storage. ESP-IDF key-value store in flash for persistent settings. |
| **OBD2** | On-Board Diagnostics protocol. Center reads engine data via CAN. |
| **Odometer** | Trip/total distance meter. Accumulates from GPS speed, persists in NVS. |
| **Outlined Text** | Text rendered with 4 shadow copies (N/S/E/W offset) behind primary label for readability. |
| **Parachute** | GPS node feature: gyro-triggered deployment system with configurable thresholds. |
| **Pod** | Generic term for a left/right-style gauge display. Supports POD1–POD8 expansion. |
| **Primary Value** | Large numeric readout centered in the arc (XXLARGE font). |
| **PSRAM** | 8 MB pseudo-static RAM on ESP32-S3. Holds LVGL frame buffers. |
| **RGB Interface** | Parallel 16-bit (RGB565) display interface. Used after SPI init on ST7701S. |
| **Display Rotation** | Software rotation of the Left/Right gauge screen content (default 120°) via LVGL's antialiased object transform — the panel is fixed glass and LVGL's native display-rotation API only does 0/90/180/270°. See the Left/Right READMEs §"Display Rotation". |
| **Secondary Box** | Small info box in the arc gap (bottom). Shows label, value, and unit. |
| **Section** | A configurable region of any screen that displays one data point. |
| **ST7701S** | LCD controller IC on the 2.8" Waveshare boards. Inits via 3-wire SPI, then RGB parallel. |
| **TCA9554** | I2C IO expander on the 2.8" boards. Controls LCD reset and SPI CS pins. |
| **WDT** | Watchdog Timer. Reboots the system if a task starves the IDLE task. |

---

*This document is the single entry point for understanding the OpenDash project.
For detailed information on any topic, follow the links to the specific documentation files listed above.*
