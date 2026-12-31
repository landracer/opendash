<!-- Licensed under Sovereign Individual License v1.0 — see LICENSE file -->
# OpenDash Changelog

> **Last updated:** 2026-12-26 — Left/Right gauge rotation moved to the LVGL **flush
> path** (the object transform was hanging the render pipeline on the ST7701S) added to
> [Unreleased] → Fixed.
> Prior: 2026-12-13 (GPS BLE-OTA reliability fix — NimBLE host pinned to core 1, matching the working Left/Right nodes).

>
> **Versioning policy.** Public versioning starts at **v0.1.0 (2026-10-02)** — the first
> true baseline. Every label below it (`v0.2.0-beta` … `v0.9.0-beta`, and the `v0.1.0`
> bootstrap entry relabelled `0.0.1`) is pre-baseline history: the 0.x-beta labels were
> *internal codenames*, never publicly versioned, all folded into the 0.1.0 baseline.
> Going forward: **semver** — minor = features, patch = fixes; v1.0.0 gates on the boost
> clean-room rewrite (TODO §6.0) + full-fleet BLE OTA hardening (TODO §1.4).
> Firmware single source of truth: `OPENDASH_VERSION_*` in
> [`common/include/opendash_common.h`](common/include/opendash_common.h).

## [Unreleased]

> Next release after baseline: **v0.2.0** (feature release). Format: Keep a_Changelog + SemVer.

### Added

- **Left/Right gauge 120° dash-mount rotation (2026-12-05):** the two 2.8" round
  pods mount at an oblique dash angle, so their screen content is now **rotated
  120° (clockwise)** in software. LVGL's native `lv_display_set_rotation()` only
  supports 0/90/180/270°, so the arbitrary angle uses LVGL's **antialiased object
  transform** (a full rotation matrix — smooth, not the blocky pixel permutation)
  applied to the `screen_gauge` + `screen_odo` roots. Config:
  `DISPLAY_ROTATION_DEG` in `left/main/display_init.h` (default 120;
  build-override `idf.py build -DDISPLAY_ROTATION_DEG=<deg>`); implemented as
  `display_apply_rotation()` in `left/main/display_init.c`, applied in
  `ui_manager_init()`; mirrored on `right/`. Touch input is not inverse-rotated
  (cycle screens via the BOOT button); the transient BLE-OTA screen is unrotated.
  Documented in the Left/Right READMEs + PROJECT_INDEX §Display Rotation.
- **Center 180° dash-mount rotation — UI + splash (2026-12-07):** the 4.3"
  center cluster mounts upside-down, so its content is now **rotated 180°**.
  180° *is* a 90°-multiple (unlike left/right's 120°), but
  `lv_display_set_rotation()` **breaks the center's
  `LV_DISPLAY_RENDER_MODE_DIRECT` + double-framebuffer flush path and leaves a
  blank panel** — so the center uses the same antialiased **object transform**
  as left/right: `display_apply_rotation(screen, deg)` in
  `center/main/display_init.c`. Applied to BOTH the main UI screen
  (`ui_manager_init()`) and the **boot splash** (`show_splash_screen()` in
  `center/main/main.c` — previously the splash rendered at 0° while the UI was
  at 180°, the jarring boot flip). Config: `DISPLAY_ROTATION_DEG` in
  `center/main/display_init.h` (default **180**; override
  `idf.py build -DDISPLAY_ROTATION_DEG=<deg>`, 0 = off). Verified on hardware.
- **GPS iteration-9 config audit + mandatory-mod canon (2026-10-19):** with the
  real command channel, the module's config was read out live: min-SNR mask =
  9 dB (factory default), `$PAIR067` search mode = GPS/GLO/GAL/BDS/QZSS all
  enabled, rate setting survives module power cycles; the module also began
  emitting genuine GNSS-style date/time. The bench unit's `Sats: 0` is thereby
  exonerated of config/protocol/firmware — residual cause is that unit's
  physical RF path (its own pre-surgery history: 3D FIX, Sats 12). The surgery
  is now documented as a **MANDATORY modification** for any unit running this
  firmware (`gps/README.md` §MANDATORY MODIFICATION). `uart_bridge.c` iteration-9
  computes PAIR checksums on-device and auto-fixes a disabled search mode.
- **GPS node UNFROZEN via owner hardware surgery — 10 Hz achieved (2026-10-19):**
  owner disassembled the AMOLED-1.75 unit and hand-wired the LC76G's native UART
  straight to the ESP32 (module **TXD→GPIO18, RXD→GPIO17**), bypassing the
  one-way I2C bridge. Iteration-8 `uart_bridge.c` (fixed 17/18, command injected
  at both bauds until answered, reacting to the module's actual `$PAIR051,<ms>`
  echo — no `$PAIR001` ACK sentence is emitted by this module) closed the loop
  live on ACM5: `$PAIR051*3E` → `$PAIR051,1000*13` (parser ALIVE) →
  `$PAIR050,100*22` → **measured GGA rate ≈10.0 Hz**. The LC76G always answered
  PAIR on its native UART at 115200; only the I2C surface was read-only. All
  former CLOSED-FINAL/1 Hz conclusions retracted — see post-mortem §12.
- **GPS iteration-7 bench executed, node CLOSED-FINAL (2026-10-19):** *(superseded
  by the surgery reversal above — pre-surgery, the NC UART really was silent)*
  firmware flashed to the real GPS node (ACM5 — measured port map now in the
  identity doc). Probe swept GPIO17/18 in both directions × {115200, 9600}:
  **silence** → the LC76G-I2C module's serial PAIR command channel is not
  connected on this board (schematic "NC" = No Connect, now measured). Same log:
  module also unresponsive on I2C (unseated/dead on this unit). 1 Hz read-only
  stands — measured, not folklore. `uart_bridge.c` stays in-tree for a future
  UART-native POD3 pod; GPS slot's configurable future is a module swap, not a
  firmware fix.
- **GPS node REOPENED for bench test (iteration-7, 2026-10-19):** owner
  schematic review proved the LC76G UART is routed to the ESP32 (RXD=GPIO17,
  TXD=GPIO18) while every firmware generation left UART1 uninitialized
  ("UART disabled" was folklore). New `gps/main/uart_bridge.c` probes UART1
  (both directions × 115200/9600), then drives `$PAIR051` query → `$PAIR050,100`
  rate set and logs the measured GGA rate. Serial-monitor verdict decides:
  ACK → node unfrozen (≤10 Hz, full PAIR command set); silence → 1 Hz stands,
  measured on the real channel for the first time.
- **Vendor ground truth vendored (2026-10-19):** the real Quectel
  `LC26G&LC76G&LC86G GNSS Protocol Specification V1.0.0` is now tracked at
  `docs/p1185254-…Preliminary.pdf` and indexed. It refines (does not reverse)
  the GPS verdict: the LC76G module natively speaks the full `$PAIR` command
  set (fix-rate 050/051 100–1000 ms, per-sentence rates 062/063, search mode
  066, standby/start 002–007/382/513) — the module is a configurable ≤10 Hz
  engine; THIS board's I2C integration is data-out-only, which is why
  spec-exact commands were bench-proven dead. Root cause is now precisely
  named: board wiring, not silicon. See post-mortem §9 and ledger §12.
- **Independent documentation audit + cleanup pass (2026-10-12):** every remaining
  I2C-as-inter-node-transport prose drift fixed (I2C is ONLY a local peripheral
  bus inside one enclosure — ESP-NOW is the sole node-to-node transport); the
  nine orphaned canon docs (DATAFLOW, TEARING, QUICK_REFERENCE, UART_CONNECTION,
  FEATURES_AND_SENSORS, BLE_OTA, BLUETOOTH_PAIRING, PER_NODE spec,
  boost-controller master) indexed into PROJECT_INDEX + readme; `docs/rgb_lcd.rst`
  provenance established (vendored ESP-IDF RGB-LCD API page — kept, header added)
  and the untracked duplicate `docs/archived/` copy deleted; GPS frozen-node audit
  findings recorded (missing boot ANNOUNCE = the "doesn't always connect"
  join-path gap; TIME_SYNC date-field bug) — see `docs/gameplan-audit.md` §11.
- **Host unit tests** (`test/`): native CMake + vendored Unity suites covering the
  wire codec (SYNC/checksum/truncation/round-trip/252-byte boundary), the data
  store + MD-vs-ECU domain id partitioning, the node-health rate/heartbeat state
  machine (instant-ONLINE, windowed OFFLINE, ACK upgrade, boot grace), and the
  parachute config default/sanitize/NVS round-trip. Runs in CI with zero hardware.
- **CI from zero to real**: `.github/workflows/build.yml` — `idf.py build` matrix
  across all 12 node projects (esp32s3 displays + esp32 controllers), firmware
  artifacts uploaded per node; `docs-lint` job (`scripts/check_docs.sh`: broken
  links, license-header coverage, pod display_init drift invariant); `unit-tests`
  job. Assets (2026-10-07 correction): CI installs the converter toolchain on
  the runner and generates the LVGL font/image C sources from the `.ttf`/`.png`
  sources before the IDF build — generated sources are deliberately NOT
  committed. The earlier mechanism claimed here ("committed generated
  fonts/images" via `OD_PREGENERATED_ASSETS=1`) was false — see
  [docs/gameplan-audit.md](docs/gameplan-audit.md) §3.
- **`dependencies.lock` committed fleet-wide** and un-ignored — component versions
  now resolve identically on every runner and every dev box.
- `docs/history/` for superseded diagnosis docs; canon/history boundary is now
  explicit.
- **Fire interlock as tested common code** (A+ P1.2): `opendash_parachute_fire_verdict()`
  in `common/` is now the single authority on energizing a MOS channel — a pure
  function whose FULL truth table (every gate, every precedence, NULL fail-safe)
  runs in `test/test_parachute.c` on every CI run. Both MOS mains now merely
  transport the verdict; no gate logic lives in `main.c` anymore.
- **Roster policy-gate core** (A+ P1.3, design: `docs/POLICY_GATE.md`):
  `opendash_roster.c` in `common/` — pure opcode-class routing (`SET_RELAY`/
  `PARACHUTE_*`/`ROSTER_PUSH` = center-class, `PARACHUTE_VOTE` = vote-class),
  one-shot bootstrap center latch, MAC+node-id-bound accepts, wrap-safe vote-seq
  dedupe, and MOS-local vote fusion (600 ms TTL, unanimous-among-pinned-voters,
  manual override). Host tables in `test/test_roster.c`.
- **P1.3 WIRED into firmware:** both MOS mains now run every inbound frame
  through `opendash_gate_decide()` — the old "first whitelisted sender wins,
  re-latch on mismatch" block is gone; the roster is NVS-persisted
  (`opendash_roster_store_*`), voters are pinned via center-pushed
  `ROSTER_PUSH 0x2C`, and each MOS fuses votes **locally** (AUTO_DETECT flag
  gates it) instead of depending on center liveness. Center auto-pushes the
  sealed roster (self + registered voters) on every node enrollment. Gate
  telemetry (`last_reason`, `ctrl_rejected`) echoes in the status blob; every
  drop is logged and counted.
- **`PERSIST_ARM` opt-in (config v2):** with the flag set, ARM state mirrors to
  NVS and restores at boot — user choice, never built-in; flag clear ⇒ boot
  stays DISARMED (standard).
- **Parser fuzzing (A+ P3.1):** `test/test_fuzz_parsers.c` — seeded, committed,
  deterministic corpora (10k frames/suite) hammering the only two
  attacker-controlled byte sinks in the system: the ESP-NOW frame codec
  (invariant: a frame is accepted **iff** canonical — re-serialization is
  byte-identical, checksum-byte corruption never verifies) and the MD payload
  decoder (hard TAG/length gates, determinism, golden-value vectors).
- **Coverage gate (A+ P3.2):** `-DOD_COVERAGE=ON` instruments the host build;
  `scripts/coverage_gate.sh` parses gcov and fails below per-file line floors
  (baseline measured 2026-10-08: protocol 80 / data_model 75 / parachute 90 /
  roster 90 / health 70 / uart 15 — floors ratchet UP only). The CI
  `unit-tests` job is now the coverage build: every CI run proves coverage,
  not just correctness.
- **Switch panel + START ENGINE sequencer on center** (design:
  `docs/POLICY_GATE.md` §8): the 28 soft buttons now live in an NVS-backed
  `channel_registry` — button→`(node, channel)` bindings + labels survive
  reflashes, re-bindable on-screen (long-press editor with node/channel
  pickers + on-screen text keyboard for labels) or over serial (`chmap`,
  `chlabel`, `panel on|off`). Boot routing
  sends the center to the panel while the engine is not running (no/low RPM =
  "engine-running parameters not met"); the first RPM reading at/above idle
  latches the home screen to the gauge views until reboot. The declarative
  `start_sequencer` step list (`SEND` / `WAIT_DP`-with-timeout / `DELAY`)
  proceeds only on wire proof — a timed-out wait fails the run — edited via
  serial `seq ...` and run from the `ENGINE SEQ` panel button.

### Changed

- **MD UART parser split:** the decode half of `opendash_uart.c` is now the
  pure, host-testable `opendash_md_parse_payload()`; the RX task decodes into
  a local frame and merges decoded fields into shared state atomically —
  behavior-identical, single-threaded host-testable.

- **Deployment config v2 wire bump:** `opendash_parachute_status_t` traded its
  pad byte for `last_reason` + `ctrl_rejected` gate counters, and
  `OPENDASH_PARACHUTE_CONFIG_VERSION` is 2 (fresh NVS defaults until center
  re-pushes — the re-flash ritual carries it fleet-wide).

- **Build config source of truth**: resolved per-node `sdkconfig` files are
  committed and `sdkconfig.defaults` is gone (see
  [docs/gameplan-audit.md](docs/gameplan-audit.md) §8) — CI now builds the same
  configuration the bench fleet actually runs.

### Fixed

- **Left/Right gauge rotation — object transform → LVGL flush-path software rotation
  (2026-12-26):** the left/right 2.8" round pods (ST7701S, 480×480,
  `LV_DISPLAY_RENDER_MODE_DIRECT`) were hung **stuck on the splash screen with IDLE1
  task-WDT storms** whenever the LVGL **object transform**
  (`lv_obj_set_style_transform_rotation`) was active at their oblique dash angle. A
  plain 0° (no transform) booted clean, isolating the transform as the culprit on this
  panel. **Fix:** rotation now happens in the **LVGL flush path** — LVGL (DIRECT mode,
  `num_fbs = 1`) renders the unrotated frame into a dedicated `s_logical_fb`, and
  `lvgl_flush_cb()` **inverse-rotates** the full frame into the panel framebuffer
  `s_panel_fb` via `rotate_frame_rgb565()` (integer q15, nearest-neighbor; out-of-frame
  corners → background, invisible on the round bezel). This mirrors the working GPS
  node's 90° flush-path transpose (`gps/main/display_init.c`). `display_apply_rotation()`
  is now a deliberate no-op. Angles tuned per-pod on the bench (cross-swap verified):
  **left = 220°, right = 120°** in `DISPLAY_ROTATION_DEG`. Verified on hardware: both
  pods boot past the splash, render the rotated UI, and run with **0 TWDT**. Center
  (180°, ST7262) is unaffected — it keeps the object transform, which works there.
  Documented in the left/right READMEs + PROJECT_INDEX + docs/hardware.md.
- Every `xTaskCreate*` call site now checks its return value and cleans up on
  failure (bt_ota worker, MD UART RX, SD logger flush, ota_serial_cmd,
  boost_live push) — previously silent on failure.
- **GPS BLE-OTA reliability — NimBLE host core pinning (2026-12-13):** the GPS
  would advertise in OTA mode but a client `connect()` then failed, or the node
  WDT-rebooted mid-handshake with `gps_broadcast`/`IDLE0` blocked on **CPU 0**.
  Root cause: the GPS's `sdkconfig` pinned the NimBLE **host** to **core 0**
  (`CONFIG_BT_NIMBLE_PINNED_TO_CORE 0`) — the same core as its own `imu_task`
  (~100 Hz) and `gps_broadcast` — so under sensor load the host was starved and
  the BLE link setup timed out. The working Left/Right nodes pin the host to
  **core 1** (matching the controller), which is the documented recipe (this
  changelog, 2026-10-08 entry). Fixed in `gps/sdkconfig`: `BT_NIMBLE_PINNED_TO_CORE`
  `0→1` (host → core 1, same as Left/Right) and `CONFIG_BT_NIMBLE_ACL_BUF_COUNT`
  `24→32` (match the working nodes). Rebuilt + flashed (`opendash_gps.bin`, 11%
  free); the generated `sdkconfig.h` confirms `CONFIG_BT_NIMBLE_PINNED_TO_CORE 1`.
  Runtime connect+transfer verification is pending the center being reachable on
  the same subnet — the GPS is a slave with **no** direct/UART OTA trigger (only
  the center's ESP-NOW `ENTER_BT_OTA`), so it must be triggered over the air to
  exercise the BLE path.
- **Center BLE-OTA task-WDT crash (2026-12-07):** the center was rebooting
  mid-transfer with `task_wdt: ui_task` — a *suspended* LVGL task that was still
  subscribed to the ~5 s task watchdog could no longer call
  `esp_task_wdt_reset()`, so the WDT fired while the client was still pushing.
  Two-part fix: `esp_task_wdt_delete(ui_task_handle)` in
  `center/main/ui_manager.c` `ui_manager_suspend()` (drop the subscription
  before parking the task) **and** `esp_task_wdt_deinit()` in
  `common/src/opendash_bt_ota.c` `opendash_bt_ota_enter()` (once the radio is
  torn down, ESP-NOW's bcast/recv tasks block forever in
  `opendash_espnow_recv()` and never feed the WDT; the node always
  `esp_restart()`s at the end, so disabling is safe). The center now stays up
  for the full ~3.5 MB transfer.
- **Node health honesty fix**: heartbeat-mode nodes (GPS, pods, relay/MOS) no
  longer stay ONLINE forever once heard, and NVS restore no longer marks
  never-heard-on-this-boot nodes as instantly ONLINE. A node now goes
  DEGRADED after ~2 missed heartbeats (90 s silence) and OFFLINE after ~4
  (180 s); any later rx/ACK restores it. This was the mechanism behind
  powered-off controllers still reading "active" on center.

### Verified on hardware

- **Center self-OTA validated end-to-end (2026-12-07):** pushed
  `center/build/opendash_center.bin` (3,473,744 B) to the center over BLE via
  `ota self` → `ble_ota.py --chunk-size 512 --connect-retries 6` → 100% (err=0)
  → VERIFYING → COMPLETE → `esp_restart()` → clean boot into `ota_0`. Post-OTA
  health: ESP-NOW running, UI up, `Rotation applied: 180 deg`, zero errors, no
  crash-loop. The center image is larger than the ~2.4 MB pods, so it needs
  512-byte chunks + a generous client cap — a 384-byte / 400 s attempt had
  timed out in-flight (~7 min); resume (the 0xFF04 OFFSET char) picked up the
  same offset on reconnect instead of re-erasing.
- **Fleet bring-up complete (2026-10-06)**: all 11 firmware nodes flashed with
  baseline-tree firmware and boot-verified by firmware tag — 6 displays via
  per-board USB-serial (by-id resolved) and all 5 relay/MOS controllers via
  the shared FT232R (download mode via BOOT+power-on; controller boards have
  no auto-reset line). relay-8ch-b heartbeat additionally proves the live
  ESP-NOW round-trip to center (`Center: ONLINE`).

## [0.1.0] — 2026-10-02 — BASELINE (first public version)

> Squashes the entire 2026 beta era (internal codenames v0.2.0-beta → v0.9.0-beta; see
> history below). Firmware version `0.1.0`, derived from the version defines in
> `common/include/opendash_common.h` — single source of truth for boot banners, the
> center splash, and the BLE OTA version response.

### Added

- 12 active node families: center, left, right, gps, pod1, pod2, mos-4ch-a/b,
  relay-4ch-hd, relay-8ch-a/b, openDstream (+ external BMS logger).
- Batched, channel-managed ESP-NOW: `DATA_BATCH (0x88)` / `SET_DATA_BATCH (0x0C)`,
  4 priority channels, per-peer quarantine/backoff, 39 opcodes, polling eliminated
  (event-driven push + data-absence offline detection) — see [`DATAFLOW.md`](DATAFLOW.md).
- MD/OBD domain-separated datapoint ids (`MD_*` vs ECU/OBD2 ranges); id-based widget
  binding makes cross-domain feed structurally impossible; one-time NVS layout migration.
- Per-node display-configuration authoring (wire format + NVS + DP catalog) with layout
  editor UI on center (Phase 2 live-apply pending — see PER_NODE_DISPLAY_CONFIG_SPEC.md).
- BLE OTA proven on LEFT/RIGHT (+POD1/POD2 recipe pending): 2M PHY, PPCP 7.5–15 ms,
  ~9.1 KB/s, auto-RESUME; `ble_ota.py` desktop client.
- Boost controller shared algorithm layer + MOS-4CH-A integration (staging; GPL-lineage
  heritage — clean-room rewrite required before public release, TODO §6.0).
- Parachute/rollover safety-deployment subsystem (pod1/pod2 IMU votes, interlocks).
- GPS/telemetry node (LC76G CASIC-over-I2C GNSS, IMU, SD logging) — subsystem CLOSED
  2026-09-29 as read-only data pipe by design (wiki/GPS-LC76G-POSTMORTEM.md).
- Audio subsystem (I2S WAV, priority queue), warning boxes, pre-flight checklist,
  unit-conversion system, dynamic font/image pipeline.

### Fixed

- Center RGB tearing: full flicker stack fixed (vsync ISR gate, batch relay, EMA damping,
  changed-only label repaints); residual micro-shimmer accepted as physical (TEARING.md).
- Silent batch drop (nested non-recursive `lvgl_mux` take) — single lock owner on the
  deliver path; wrong PPCP symbol prefix throughput bug; WDT screen-switch crash;
  MD UART frame-loss handled by STX re-scan; GT911 reset/probe sequence.

## Beta-era history (internal codenames — pre-baseline, folded into 0.1.0)

| Internal label | Period | Status |
|---|---|---|
| `v0.1.0` entry below, relabelled `0.0.1` | 2026-02-21 | retroactive — bootstrap |
| undated block below (GPS v15L2, pod UI) | 2026-02→04 | folded into 0.1.0 |
| `v0.2.0-beta` … `v0.9.0-beta` below | 2026-03→09 | codenames, folded into 0.1.0 |

_Sections below are retained verbatim as the development record. Dates are as originally
_recorded; beta-era ordering is approximate (v0.3.0-beta was logged out of order)._

## [v0.9.0-beta] - 2026-09 — MD/OBD Domain Separation & RIGHT Pod Compliance

### Added — domain-separated datapoints (see DATAFLOW.md §4)

- MD-native channels now travel under dedicated MD-domain ids (`MD_RPM` 0x0117;
  0x0800 block: `MD_LAMBDA`, `MD_MAF`, `MD_BOOST`, `MD_BAT`, `MD_OIL_TEMP`,
  `MD_OIL_PRESS`, VDO spares, `MD_SPEED`, `MD_CASE_TEMP`, `MD_EFR_SPEED`,
  `MD_KNOCK`, `MD_THROTTLE`, `MD_GEAR`). ECU/OBD2 values keep the shared
  engine ids (0x0100 range). Id-based widget binding makes cross-domain
  feed structurally impossible.
- LEFT forwards two independent `DATA_BATCH (0x88)` frames per UART frame.
  `obd2_present` is a UI/config capability flag — **never** a wire-gate
  (gating on it was regression #1: bench flags byte = 0 → whole ECU space dark).
- Center `load_layouts_from_nvs()` one-time-migrates pre-split NVS layouts
  and re-persists.

### Fixed — silent batch drop (regression #2)

Medium-channel batch fan-out wrapped the fan-out loop in an outer
`display_lvgl_lock()` while `master_dp_deliver()` takes the same
**non-recursive** `lvgl_mux` per datapoint → nested take timed out and
silently dropped every batched value. Outer lock removed;
`master_dp_deliver()` is the single lock owner on that path.

### Fixed / changed — RIGHT pod brought up to current architecture

- RIGHT's dispatcher only handled single `SET_DATA_POINT`; every relayed
  `SET_DATA_BATCH (0x0C)` fell into `default: unhandled` → the pod displayed
  nothing. Batch handler added (parse `[count][id:2][f32]×N` → fan-out).
- LEFT also receives the relay now (its WATER page binds ECU-domain
  `COOLANT_TEMP`, which only ever arrives via the relay).
- LEFT + RIGHT `s_gauge_pages[]` now identical: OIL PRESS(`MD_OIL_PRESS`)+
  BOOST(`MD_BOOST`) / WATER(`COOLANT`)+SPEED(`GPS`) / RPM(`MD_RPM`)+
  LAM(`MD_LAMBDA`, shift-light) / ODO.

### Removed — tearing-debug telemetry

`UI-DBG` 500 ms probe (center ui_manager.c), `display_init_dbg_flush()` and
`s_dbg_flush_*` counters (center display_init.c/h). Display shimmer on the
4.3" panel is an accepted hardware limitation (QSPI/RGB + PSRAM bandwidth).

## [v0.4.1-beta] - 2026-06 — OTA Hardening, Full-Fleet Coverage & Protocol Polish

### Fixed — LEFT sdkconfig: wrong PPCP symbol prefix (silent throughput regression)

LEFT's initial OTA fix used the wrong sdkconfig key prefix
`CONFIG_BT_NIMBLE_PPCP_*` — silently ignored by ESP-IDF v6.1. The correct
prefix is `CONFIG_BT_NIMBLE_SVC_GAP_PPCP_*` (via the IDF `BT_NIMBLE_SVC_GAP`
Kconfig group). Result: BlueZ never read the Peripheral Preferred Connection
Parameters, so the connection interval stayed at its default 60 ms → ~3.5 KB/s
throughput. RIGHT had always used the correct prefix and achieved 9.1 KB/s.

LEFT rebuilt with full corrected config (`left/sdkconfig.defaults`):
```
CONFIG_BT_NIMBLE_SVC_GAP_PPCP_MIN_CONN_INTERVAL=6    # 7.5 ms
CONFIG_BT_NIMBLE_SVC_GAP_PPCP_MAX_CONN_INTERVAL=12   # 15 ms
CONFIG_BT_NIMBLE_SVC_GAP_PPCP_SLAVE_LATENCY=0
CONFIG_BT_NIMBLE_SVC_GAP_PPCP_SUPERVISION_TMO=3200   # 32 s
CONFIG_BT_NIMBLE_LL_CFG_FEAT_LE_2M_PHY=y             # 2× throughput
CONFIG_BT_NIMBLE_ACL_BUF_COUNT=32
CONFIG_BT_CTRL_PINNED_TO_CORE_1=y
CONFIG_BT_NIMBLE_PINNED_TO_CORE_1=y
```
Expected throughput post-rebuild: ~9 KB/s (≈5 min for 2.4 MB image, matching RIGHT).

### Added — `ble_ota.py` expanded command set

| Flag | Purpose |
|---|---|
| `--list` / `-l` | Scan only; print all `OpenDash-*-OTA` advertisers with RSSI, then exit. Use before flashing to confirm the node is advertising. |
| `--device PREFIX` / `-d` | Connect to first advertiser whose name starts with this prefix (e.g. `-d "OpenDash-MOS"`) instead of using the `--node` alias. |
| `--address MAC` / `-a` | Skip scan entirely; connect by known BLE MAC. Fastest path when MAC is known. |
| `--scan-timeout SEC` | Override the default 20 s scan window. |
| `--chunk-size N` | Bytes per BLE write (default 512, maximum negotiable). Do not reduce below 128. |

### Added — Full-fleet BLE OTA coverage

All 11 node families now document BLE OTA: center, left, right, gps, pod1, pod2,
relay-4ch-hd, relay-8ch-a, relay-8ch-b, mos-4ch-a, mos-4ch-b.

`BLE_OTA.md` completely rewritten to cover the full fleet:
- **Two trigger paths**: CENTER touch UI (Config → OTA Flash, preferred) and
  `ota <node>` console command (fallback / developer workflow).
- Per-node firmware binary path table.
- Complete GATT service reference (service `0x00FF`, characteristics `0xFF01`
  CTRL / `0xFF02` DATA / `0xFF03` STATUS, all state codes).
- `--list` discovery workflow — scan before you flash.
- Troubleshooting table covering all known failure modes.

### Fixed — CENTER demo data path verified safe

Verified that `OPENDASH_DATASRC_DEMO` does not feed the live gauge display
when MD / ESP-NOW sensor data is present. The demo generator does not
interfere with production sensor data in normal operation.

### In Progress — OTA handler divergence audit (GPS / POD1 / POD2)

Systematic comparison of `ENTER_BT_OTA` handling across all nodes:

| Node | CPU1 pinning | Correct PPCP prefix | 2M PHY | Suspend sequence | Status |
|---|---|---|---|---|---|
| LEFT | ✅ | ✅ (rebuilt Jun 2026) | ✅ | ✅ | **Hardened** |
| RIGHT | ✅ | ✅ | ✅ | ✅ | **Hardened** |
| GPS | ❌ | ❌ | ❌ | ❌ | Fragile — needs hardening |
| POD1 | ❌ | ❌ | ❌ | ❌ | Fragile — needs hardening |
| POD2 | ❌ | ❌ | ❌ | ❌ | Fragile — needs hardening |
| relay/mos | N/A (no RGB DMA) | Partial | N/A | N/A | Works reliably as-is |

GPS / POD1 / POD2 work in practice (no RGB DMA contention) but are at risk
of intermittent disconnects under high CPU load. Hardening tracked in TODO §1.4 (renumbered).

### Known issues — targeted for v0.5.0

- **CENTER Config page OTA status**: per-node online indicator and OTA button
  active state not reliably reflecting live `node_health` state in the CONFIG
  screen (`center/main/ui_manager.c` ~L3509–3598).
- **Multi-click OTA race**: issuing `ota <node>` twice (or tapping the UI
  button twice) fires a second `ENTER_BT_OTA` burst mid-BT-init on the slave,
  causing an unpredictable state. A 10 s per-node lockout is needed in
  `center/main/espnow_master.c`.

### Added — Boost Controller Implementation

Closed-loop boost control implemented on MOS-4CH-A/B nodes with:

- **32-point RPM maps × 6 gears × 3 modes** (OFF/NORMAL/RACE)
- **Dual-gain PID** (aggressive/conservative) for responsive control
- **NORMAL defaults**: 14 psi, RACE defaults: 36 psi
- **NVS persistence** with schema version 2
- **Safety flags** (8 bits) for monitoring system health
- **Paginated 2×16 cell editor** in Center UI for map configuration
- **Mode toggle** in Center UI for switching between OFF/NORMAL/RACE
- **MOS-4CH-A/B integration** with BLE OTA support

### Added — Parachute Deployment System

Distributed parachute deployment system added to MOS-4CH-A/B nodes with:

- **Thresholds**: deploy=45°, warning=25°, sustain=200ms, rate=300°/s
- **LATCH (default) or PULSE mode** via `OPENDASH_PARACHUTE_FLAG_FIRE_PULSE`
- **Distributed voting** with rollover detector
- **Channel conflict safeguards** for shared GPIO channels (CH0=GPIO16, CH1=GPIO17, CH2=GPIO26, CH3=GPIO27)
- **ARM state** is transient (never NVS-persisted — always boots DISARMED)
- **Config NVS-persisted** for all system parameters

### Added — Channel Conflict Safeguards

Runtime safeguards implemented to prevent conflicts between:
- Boost PWM output (MOS_BOOST_PWM_CHANNEL=3 = CH3)
- Relay SET_RELAY commands
- Parachute fire commands
- All sharing the same 4 GPIO channels (CH0=GPIO16, CH1=GPIO17, CH2=GPIO26, CH3=GPIO27)

- **Boost compute task** releases channels it no longer owns via `prev_mask & ~mask` pattern
- **BLE OTA handler** kills all PWM+FETs before entry to prevent conflicts
- **Parachute fire** is idempotent (no effect if already fired)
- **ARM state** is never NVS-persisted (always boots DISARMED)
- **Center MAC discovery filter** excludes SYSTEM command to prevent GPS TIME_SYNC from hijacking relay/parachute unicast routing

---

## [v0.4.0-beta] - 2026-05 — BLE OTA on Round Pods (LEFT/RIGHT)

### Fixed — BLE OTA on RGB-driven displays (LEFT & RIGHT)
For weeks, BLE OTA worked on POD1/POD2/GPS but the round 480×480 pods
silently dropped the BLE link on connect, before NimBLE could log
`BLE connected`. Root cause was a **three-way starvation**: the RGB LCD
bounce-buffer DMA on CPU0 saturated the PSRAM bus, LVGL+UART tasks added
CPU contention, and the BT controller's link-layer ISR could not service
the HCI completion in time. BlueZ reported "Connected" optimistically,
then dropped the link a few seconds later.

The fix is a recipe — all parts are required, none alone is sufficient:

1. **OTA-mode shutdown sequence** in `ENTER_BT_OTA` handler:
   `ui_manager_suspend()` → `opendash_uart_suspend()` (LEFT only) →
   `display_pause_for_ota()`. The display function now calls
   `esp_lcd_panel_del()` and nulls the handle — it does not just blank
   the backlight. This frees the bounce DMA before BT initialises.
2. **Pin BT controller + NimBLE host to CPU1**:
   `CONFIG_BT_CTRL_PINNED_TO_CORE_1=y`,
   `CONFIG_BT_NIMBLE_PINNED_TO_CORE_1=y`. Without this, link-layer ISRs
   are starved by residual CPU0 activity.
3. **Throughput-optimised PPCP + LE 2M PHY + larger ACL pool**:
   `CONFIG_BT_NIMBLE_SVC_GAP_PPCP_*` (7.5 ms–15 ms interval, 32 s
   supervision), `CONFIG_BT_NIMBLE_LL_CFG_FEAT_LE_2M_PHY=y`,
   `CONFIG_BT_NIMBLE_ACL_BUF_COUNT=32`. The **2M PHY** is the biggest
   single win.
4. **Device-side OTA completion timeout** in `common/src/opendash_bt_ota.c`
   bumped from 5 min → 30 min to tolerate slow links and mid-OTA stalls.
5. **Client (`ble_ota.py`):** default chunk size doubled to 512 B (max
   negotiable), connect-retry with auto-RESUME from last server offset.

### Performance
| Pod | Bytes | Wall time | Throughput |
|---|---|---|---|
| LEFT  | 2,458,176 | ~11 min 40 s | ~3.5 KB/s (no 2M PHY) |
| RIGHT | 2,425,520 | **4 min 31 s** | **~9.1 KB/s (2M PHY enabled)** |

LEFT has now been rebuilt with the same RIGHT-class config and is
expected to match the ~4-5 min figure on next OTA.

### Operational
- New CENTER console command: `ota right` (and `ota left`, `ota gps`)
  sends `ENTER_BT_OTA` x3 over ESP-NOW.
- `ble_ota.py --node {left,right,gps,pod1,pod2}` auto-scans for the
  advertising name `OpenDash-<NODE>-OTA`; no MAC needed.
- Mid-OTA disconnects are handled: re-running the client picks up at
  the last verified offset via the OTA partition's persisted state.

### Reference
- Full recipe and root-cause analysis: [`BLE_OTA.md`](./BLE_OTA.md)
- New end-user wiki guide: [`wiki/ota-bluetooth.md`](./wiki/ota-bluetooth.md)
- Android OTA plan: [`wiki/ota-android-plan.md`](./wiki/ota-android-plan.md)

---

## [v0.3.0-beta] - 2026-07 — RTC, VESC Data Model, SD Logging, Boot Button

### Added — PCF85063 Real-Time Clock Driver
- **`opendash_rtc.c/h`** in common/ — dual-API driver supporting both
  legacy `driver/i2c.h` (left/right) and new `driver/i2c_master.h` (GPS).
- BCD encode/decode, OS bit validation, 24-hour mode, system clock sync
  via `settimeofday()`. Probes I2C address 0x51 at init.
- **Left + Right:** `opendash_rtc_init(I2C_MASTER_PORT)` → sync system clock.
- **GPS:** `opendash_rtc_init_master(display_get_i2c_handle())` → sync.
- **Center:** No PCF85063 on 4.3" Waveshare board (uses ESP-NOW time sync).

### Added — VESC & BMS Data Model (opendash_data_model.h)
- Full **VESC 0x0600 range** (25 data points): eRPM, current, duty, Ah,
  Ah_charged, Wh, Wh_charged, FET temp, motor temp, current_in, PID pos,
  tacho, V_in, ADC1-3, PPM, RPM, power_in, power_motor, fault code.
- **Wheel speed:** FL/FR/RL/RR RPM (0x0620-0x0623) + average (0x0624).
- **BMS extended block:** SOH (0x0409), IC temp (0x040A), balance status
  (0x040B), charging state (0x040C), energy charged (0x040D).

### Added — GPS SD Card Logging
- Wired `sd_logger.c` into GPS CMakeLists + main.c (was orphaned code).
- Added `fatfs` and `sdmmc` components to GPS build.
- SD logger init/start in app_main, `sd_logger_log_snapshot()` called in
  data_broadcast_task at 5 Hz with GPS + IMU + engine data.
- SDMMC 1-line mode: CLK=GPIO2, CMD=GPIO1, D0=GPIO3.

### Added — Boot Button Long Press (Right Pod)
- Replicated left's 5-second long press → odometer reset to right pod.
- `button_long_press_cb_t` typedef + `display_register_long_press_cb()` API.
- `button_read_task` upgraded from simple debounce to held-counter approach
  with long press detection (500 ticks × 10ms = 5s).
- 3-beep buzzer feedback + immediate NVS save + UI update.

### Changed — Common Component Build
- `esp_driver_i2c` added to common REQUIRES (for RTC header `driver/i2c_master.h`).

### Documentation
- TODO.md updated with RTC, VESC, SD logging, MD Hz findings.
- rAtTrax-BMS TODO.md updated with complete OpenDash data point ID mapping
  table (30+ entries) and concrete ESP-NOW integration plan.
- VESC CAN IDs in BMS project flagged as non-standard (0x401/0x402 vs
  standard extended EID format).

---

## [v0.2.0-beta] - 2026-03-20 — MultiDisplay Integration / Beta Release

> First end-to-end sensor data flowing from MultiDisplay hardware through
> Bluetooth to all OpenDash display units. Project officially enters Beta.

### Added — MultiDisplay UART Integration
- **Binary frame parser** (`opendash_uart.c`) — Parses SERIALOUT_BINARY
  95-byte frames: STX(0x02) TAG(0x5F) payload[93] ETX(0x03). Little-endian
  AVR field extraction via `rd_u16()`, `rd_s16()`, `rd_u32()` helpers.
- **GPIO20 (USB D+) UART RX** — Reclaimed J9 DP pin from USB-Serial/JTAG
  PHY via `usb_serial_jtag_ll_phy_enable_pad(false)`. ROM bootloader
  re-enables automatically for flashing — zero user impact.
- **All 8 EGT channels** parsed, forwarded to Center, and pushed to UI.
  Data point IDs: EGT1-EGT4 (0x0112-0x0115), EGT5-EGT8 (0x0118-0x011B).
- **Full sensor extraction:** RPM, boost, throttle, lambda, LMM, battery
  voltage, 3×VDO temperature, 3×VDO pressure, vehicle speed, gear,
  N75 duty cycle, requested boost, EFR turbo speed, knock, case temp.
- **Connection state machine:** WAITING → RECEIVING → TIMEOUT with
  automatic HC-05 reconnect attempt on data loss.
- **UART diagnostic heartbeat** — 5-second interval logs byte count,
  STX detection count, and connection status.
- **GPIO activity probe** — Startup diagnostic samples RX pin 2000 times
  to confirm signal presence before UART configuration.
- **Toggleable debug logging** — `OPENDASH_UART_DEBUG` compile flag in
  `opendash_uart.h` (0=production quiet, 1=verbose per-frame output).
- `esp_hal_usb` added to common component PRIV_REQUIRES.

### Added — ESP-NOW Data Relay
- Left gauge pod now forwards all MD data points to Center via ESP-NOW
  DATA_RESPONSE messages (previously only EGT1 and EGT2).
- Center receives and displays: RPM (sweeps on arc), boost, EGTs, lambda,
  battery voltage, oil pressure/temperature, mass air flow.
- Center forwards received data to Right gauge pod.

### Added — Documentation
- `UART_CONNECTION.md` — Complete rewrite. GPIO20 pin assignment, full
  binary protocol byte map with offset defines, HC-05 wiring, data flow
  architecture diagram, receiver state machine description.
- `SERIAL_PROTOCOL.md` (in multidisplay repo) — Canonical 400+ line binary
  protocol specification: complete byte map, parsing pseudocode, scaling
  tables, EGT details, build variant differences, receiver state machine.
- `BLUETOOTH_PAIRING.md` — End-user guide for HC-05 master + HC-06 slave
  Bluetooth pairing with AT command sequences.
- `FEATURES_AND_SENSORS.md` — Complete sensor capability matrix showing
  everything MultiDisplay provides and OpenDash can display.
- `docs/LAP_TRACKING_PLAN.md` — Detailed design for BonoGPS-inspired
  on-device lap timing: line crossing detection, sector timing, predictive
  lap delta, u-blox UBX configuration.
- Updated `TODO.md` — Comprehensive overhaul: checked off completed items,
  added §1.3 display flicker fix, §1.4 Bad ETX frame loss, §5.2 UART
  protocol section, §5.4 VESC/BMS integration, §10.3 sensor matrix,
  §10.5 lap tracking plan, §10.6 OBDII/ELM327 future.

### Changed
- `OPENDASH_UART_DEBUG` default: 1 → 0 (eliminates 100Hz log spam that
  caused left display rendering flicker).
- "STX+TAG detected" log level: `ESP_LOGI` → `ESP_LOGD`.
- EGT max calculation: was `max(egt[0], egt[1])`, now scans all 8 channels.
- `forward_md_data_to_center()`: expanded from 2 EGTs to all 8.
- Center demo data: engine demo does NOT auto-halt when real MD data arrives —
  data-source switch stays manual via the UI (earlier note claimed auto-halt;
  not implemented — see TODO §2.1)

### Fixed
- **Left display flicker/blanking** — Caused by `ESP_LOGI` on every parsed
  frame at 100Hz (~100 log prints/second saturating UART0 console and
  starving LCD refresh). Fixed by setting `OPENDASH_UART_DEBUG=0`.
- **GPIO44 bus contention** — CH343P UART-to-USB bridge on J10 permanently
  drives GPIO44 HIGH, preventing external UART input. Switched to GPIO20.
- **Missing EGT channels** — Only EGT[0] and EGT[1] were forwarded and
  displayed. Now all 8 channels forwarded, displayed, and logged.

## [pre-baseline, date not recorded] — GPS I2C driver (v15L2) + early gauge-pod UI

### Added — GPS I2C Driver (v15L2 Production)
- **LC76G GPS I2C driver** — Stable production code (`gps_handler.c` v15L2)
- CASIC I2C protocol implementation: 0x50 (write), 0x54 (read), 0x58 (data write)
- Six-mechanism I2C communication stack:
  - PMIC power cycle (5s off / 5s boot wait)
  - I2C WAKE (CW config + 0x58 dummy write)
  - Activation via `transmit_receive(0x50)`
  - **Primer** (TxRx + data_req + drain read) — at boot AND recovery
  - **Per-read WAKE** (CW+0x58 after every successful data read)
  - **Re-prime + drain** on RX failures — prevents avail poisoning
- Automatic recovery: PMIC power cycle after 100 consecutive RX failures
- Bus reset with 50 ms delay (tuned optimal for shared bus)
- NMEA parsing: GGA, RMC, GSV, GSA, GLL, VTG, TXT, PQTM
- 3D Fix verified: 9-16 sats, HDOP 0.7-1.1, continuous 100-125s flow
- 62,000-95,000 bytes per 5-minute run

### Added — Documentation
- `wiki/LC76G-I2C-GPS-Driver-Guide.md` v2.0.0 — sole authoritative GPS reference
- `wiki/LC76G-10Hz-Spec-Breakout.md` — 10 Hz logging capability analysis
- Cross-reference annotations in `gps_handler.c` → wiki guide sections
- ARCHIVE headers on 11 historical/deprecated files
- Comprehensive troubleshooting: [2C2C2C2C], [4D4D4D4D], bus degradation

### Changed
- `gps/README.md` — Complete rewrite (UART→I2C, correct addresses, CST9217)
- `gps/INTENSIVE_TODO.md` — Fixed I2C addresses (0x28/0x2A → 0x50/0x54/0x58)
- `docs/hardware.md` — GPS pins corrected (UART→I2C CASIC)

### Added
- Enhanced UI implementation for Left/Right gauge pods
- Real-time data point display capability
- Proper I2C data handling for all display units
- Support for multiple data points per unit
- Dynamic unit formatting based on data type
- Arc gauge visualization for data points

### Changed
- Left/Right UI manager now properly handles data updates from Center unit
- Replaced placeholder UI with functional data display
- Improved data point mapping and formatting
- Enhanced error handling and logging

### Fixed
- Data display now updates properly with real values from I2C system
- Arc gauge now responds to data point values
- UI layout now properly displays data point information

## [0.0.1] — 2026-02-21 (retroactive label) — Project bootstrap

### Added
- Initial project structure and baseline implementations
- Center display with multi-mode UI
- GPS/Telemetry unit with specialized layouts
- Left/Right gauge pods with basic UI
- I2C communication protocol implementation
- Data model and display configuration system

### Changed
- Project documentation and README files

### Fixed
- Initial build and compilation issues
