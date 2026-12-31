<!-- Licensed under Sovereign Individual License v1.0 — see LICENSE file -->
# OpenDash — Center Display (4.3" LCD)

> **Last updated:** 2026-12-07 — Display Rotation (180° dash-mount) and BLE OTA
> sections added (center is OTA'd via `ota self`; `lv_display_set_rotation` breaks
> the DIRECT-mode + double-FB flush, so the center uses the LVGL object transform).
> Prior: 2026-10-21 dated-header rollout.

This is the Center Display project for OpenDash, running on the Waveshare ESP32-S3-Touch-LCD-4.3 hardware.

## Hardware Specifications

- **Board:** Waveshare ESP32-S3-Touch-LCD-4.3
- **Display:** 800×480 IPS LCD (ST7262 controller)
- **Touch:** Capacitive touch (GT911)
- **MCU:** ESP32-S3 dual-core @ 240MHz
- **Flash:** 16MB
- **PSRAM:** 8MB Octal SPI
- **Role:** I2C Master, main display coordinator

## Features

- **Professional Layout:** RPM arc gauge, 6-section data grid, status bar
- **Configurable Data Points:** Each section can display any data point
- **Touch Interface:** Tap to configure, swipe to navigate
- **Software Switch Panel:** 28 NVS-persistent soft buttons (button→relay
  bindings editable on-screen); boots to the panel while the engine is off
- **START ENGINE Sequencer:** declarative NVS step list (SEND/WAIT_DP/DELAY),
  runs only on wire-proof, editable over serial
- **I2C Master:** Coordinates communication with Left, Right, and GPS displays
- **OBD2/CAN Support:** Direct connection to vehicle ECU

## Building & Flashing

### Prerequisites

1. **ESP-IDF v6.1** installed
2. **Visual Studio Code** with ESP-IDF extension (recommended)
3. **USB-C cable** for programming and power

### Command Line Build

```bash
cd center/
source ~/esp/esp-idf/export.sh   # Set up ESP-IDF environment
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

### Visual Studio Code Build

1. Open this folder in VS Code
2. Press **F1** and select **ESP-IDF: Set Espressif device target**
3. Select **ESP32-S3**
4. Press **F1** and select **ESP-IDF: Build your project**
5. Press **F1** and select **ESP-IDF: Flash your project**
6. Press **F1** and select **ESP-IDF: Monitor device**

## Project Structure

```
center/
├── CMakeLists.txt                # Main project CMake file
├── sdkconfig            # ESP-IDF configuration defaults
├── README.md                     # This file
└── main/
    ├── CMakeLists.txt            # Main component CMake file
    ├── idf_component.yml         # Component dependencies (LVGL, etc.)
    ├── main.c                    # Application entry point
    ├── display_init.c/h          # Display hardware initialization
    ├── ui_manager.c/h            # LVGL UI management
    ├── channel_registry.c/h      # NVS-persistent button→(node,channel) registry
    └── start_sequencer.c/h       # Declarative START ENGINE step runner
```

## Display System Architecture

### Single-Screen, Multi-Display-Mode Design

The Center Display uses a **resource-efficient architecture** with one LVGL screen object that cycles through multiple display modes:

- ✅ **Minimal Memory Footprint:** Single screen tree = fewer LVGL objects
- ✅ **Maximum CPU Efficiency:** No object recreation on mode switch
- ✅ **Flexible Extensibility:** Add unlimited display modes without memory bloat
- ✅ **Thread-Safe:** All UI objects created once during init (on UI task)

### Display Modes

Each display mode shows the same physical layout with different data:

| Mode | Center Gauge | Left Column | Right Column |
|------|--------------|-------------|--------------|
| **ENGINE** | RPM Arc | Coolant °C, GPS Speed, Boost kPa | Oil Temp °C, Lap Time, AFR |
| **GPS** | Speed Arc | Altitude m, Sat Count, Heading ° | Latitude, HDOP, Accuracy |

**Operation:**
- Press **Boot Button (GPIO0)** to cycle between modes
- Screen shows ~2s per mode by default (customizable)
- Data updates in real-time regardless of mode
- All sections display placeholder "---" until data is available

### Default UI Layout

```
┌──────────────┬──────────────────────┬──────────────┐
│   LABEL 0    │                      │   LABEL 3    │
│              │   CENTER ARC         │              │
│   VALUE 0    │  (RPM or Speed)      │   VALUE 3    │
│   Max: ___   │                      │   Max: ___   │
├──────────────┼──────────────────────┼──────────────┤
│   LABEL 1    │                      │   LABEL 4    │
│   VALUE 1    │                      │   VALUE 4    │
│   Max: ___   │                      │   Max: ___   │
├──────────────┼──────────────────────┼──────────────┤
│   LABEL 2    │                      │   LABEL 5    │
│   VALUE 2    │                      │   VALUE 5    │
│   Max: ___   │                      │   Max: ___   │
├──────────────┴──────────────────────┴──────────────┤
│              Status Bar (Mode Indicator)           │
└─────────────────────────────────────────────────────┘
```

## Switch Panel (Software Channel Control)

The relay grid screen (`DISPLAY_MODE_RELAY`) is a **software switch panel**,
not just a debug screen:

- **28 soft buttons**, each bound to a `(node, channel)` pair with a human
  label. The whole table lives in NVS (`channel_registry.c`) — bindings and
  labels survive reboots **and reflashes**.
- **Boot routing:** while *panel auto* is enabled and the engine is not
  running (no RPM in the dp cache, or RPM below the idle threshold — the
  "engine running parameters" are **not met**), the center boots **straight
  into the panel**. The first RPM reading at/above idle latches the home
  screen to the gauge views until the next reboot.
- **Toggle:** tap a button → `SET_RELAY` goes out via ESP-NOW (through the
  roster policy gate); the box repaints ON/OFF, orange border = node offline.
- **Re-bind:** long-press any button (or tap **EDIT MAP** in the status bar) →
  editor overlay: pick NODE (RLY4 / RLY-A / RLY-B / MOS-A / MOS-B) + CH,
  **RENAME BUTTON** opens the on-screen text keyboard (same modal-keyboard
  pattern as the boost numeric keypad) for a custom label, `RESET DEFAULTS`,
  `BOOT TOGGLE` (enable/disable boot-to-panel routing), `CLOSE`. While the
  editor is open, taps **select** — the wire is never energized by an editing
  tap, and swipes can't cycle screens out from under the editor.
- **Serial editing:**
  `chmap <btn 0-27> <relay4|relay8a|relay8b|mosa|mosb> <ch 0-7>` re-binds a
  button; `chlabel <btn> <text>` sets a custom label from the console;
  `panel on|off` toggles boot routing. All write through to NVS immediately.

## START ENGINE Sequencer

The cranking routine is **data, not code** (`start_sequencer.c`): an ordered
step list in NVS, run by the **ENGINE SEQ** button (or `seq run` over serial).

| Step | Meaning |
|------|---------|
| `send <node> <ch> <0\|1>` | Command a channel (through the policy gate) |
| `wait <dp-id> <min> <max> <timeout×100ms>` | Block until the data point proves the condition on the wire — **timeout fails the run**, never proceeds on assumed state |
| `delay <ms>` | Fixed wait |

Console grammar: `seq show | clear | save | run | stop`,
`seq add send <node> <ch> <0|1>`, `seq add wait <dp-id> <min> <max> <timeout×100ms>`,
`seq add delay <ms>`. Progress shows live on the ENGINE SEQ button
(`SEQ 2/2`, `SEQ DONE`, `SEQ FAIL@n`). The shipped default program is a
placeholder: fuel-pump channel ON → wait RPM ≥ 150 within 8 s.

## Creating Custom Display Modes

### Standard Practice: Data-Only Customization

**Most common use case:** Change which data points appear in each section without modifying layout.

**Steps:**

1. **Edit `main/ui_manager.c`** — Find the `mode_configs` array:

```c
static const display_mode_config_t mode_configs[DISPLAY_MODE_COUNT] = {
    [DISPLAY_MODE_ENGINE] = {
        .section_labels = {"COOLANT °C", "GPS SPEED", "BOOST kPa", "OIL TEMP °C", "LAP TIME", "AFR"},
        .status_text = "MODE: ENGINE | Press boot button to switch"
    },
    [DISPLAY_MODE_GPS] = {
        .section_labels = {"ALTITUDE m", "SAT COUNT", "HEADING °", "LATITUDE", "HDOP", "ACCURACY"},
        .status_text = "MODE: GPS | Press boot button to switch"
    }
    /* ADD NEW MODES HERE */
};
```

2. **Add a new mode to the enum:**

```c
typedef enum {
    DISPLAY_MODE_ENGINE = 0,
    DISPLAY_MODE_GPS = 1,
    DISPLAY_MODE_CUSTOM = 2,      /* NEW MODE */
    DISPLAY_MODE_COUNT = 3         /* UPDATE THIS */
} display_mode_t;
```

3. **Add configuration for the new mode:**

```c
[DISPLAY_MODE_CUSTOM] = {
    .section_labels = {"YOUR LABEL 0", "YOUR LABEL 1", "YOUR LABEL 2", 
                       "YOUR LABEL 3", "YOUR LABEL 4", "YOUR LABEL 5"},
    .status_text = "MODE: CUSTOM | Press boot button to switch"
}
```

4. **Update `ui_manager.h`** — Change `DISPLAY_MODE_COUNT` if you modified the enum

5. **Rebuild and flash:**
```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

### Advanced: Custom Layout Design

**For completely different layouts** (different section sizes, positions, gauges, etc.):

This requires **custom LVGL implementation**. The `display_init.c` provides several examples you can extend:

- `create_rpm_arc()` — Speed/RPM gauge pattern
- `create_data_section()` — Standard data box with label/value/max
- `create_screen_layout()` — Main layout structure

**Resources for custom LVGL development:**

- 📖 **LVGL 9.x Docs:** https://docs.lvgl.io/master/
- 💡 **LVGL Examples:** https://docs.lvgl.io/master/examples.html
- 🔧 **LVGL GitHub:** https://github.com/lvgl/lvgl
- 📚 **Widget Documentation:** https://docs.lvgl.io/master/widgets/index.html

**General approach:**

1. Create a new function `create_screen_custom_layout()` in `ui_manager.c`
2. Design your LVGL widgets (arcs, bars, gauges, images, etc.)
3. Store references in the `screen_layout` struct for later updates
4. Call from `ui_manager_init()` during boot
5. Update `ui_manager_update_value()` to route data to your custom widgets

**Thread Safety:** All LVGL object creation must happen on the UI task (core 1) with LVGL mutex locked. See display_init.c for examples of `display_lvgl_lock()` usage.

---

### Future: Standard Layout Switcher (TODO)

Once multiple layout templates are available from the community, implement:

- **Layout Selection Menu:** Boot-time or runtime picker
- **Layout Registry:** Define available layouts with metadata
- **Dynamic Loading:** Support multiple layout .c files
- **Configuration Storage:** Save user's layout choice to NVS

This will allow end-users to **quickly switch between professional templates** without coding.



## Display Rotation (180° dash-mount orientation)

The 4.3" center cluster is mounted **upside-down** in the dash, so its screen
content is **rotated 180°** in software — both the main UI and the boot splash.

> **Why not the native API?** 180° *is* a 90°-multiple, but
> `lv_display_set_rotation()` **breaks the center's `LV_DISPLAY_RENDER_MODE_DIRECT`
> + double-framebuffer flush path and leaves a blank panel.** So the center uses
> LVGL's **antialiased object transform** (a full rotation matrix — smooth, not the
> blocky pixel permutation) applied to the screen root. Do **not** "simplify" this
> to the native rotation API — it doesn't work on this driver.
>
> **Center vs. left/right:** the object transform *works* here at 180°. The left/right
> ST7701S pods, at an arbitrary oblique angle, **hung the render pipeline with the
> object transform** and instead rotate in the **LVGL flush path** (software
> inverse-rotation) — see `left/README.md` / `right/README.md` §"Display Rotation".

| Item | Detail |
|---|---|
| **Angle** | `DISPLAY_ROTATION_DEG` in `main/display_init.h` — default **180**, build-overridable |
| **API** | `display_apply_rotation(screen, deg)` in `main/display_init.c` |
| **Applied at** | `ui_manager_init()` (main UI) **and** `show_splash_screen()` in `main/main.c` (the splash is a separate screen; without this it rendered at 0° while the UI was at 180° — the boot flip) |
| **Tuning** | `idf.py build -DDISPLAY_ROTATION_DEG=<deg>` (0 = off) |
| **Caveats** | Touch input not inverse-rotated (cycle screens via the BOOT button); the transient BLE-OTA screen is unrotated |

## BLE OTA

The center can be updated over BLE — both as the **master that pushes OTA to
other nodes** and as a **target that is itself OTA'd**.

- **OTA a slave node:** from the dash — **Config → OTA Flash → pick node** (sends
  `ENTER_BT_OTA` over ESP-NOW), or over serial `ota <node>` (e.g. `ota left`).
- **OTA this center:** the center is the ESP-NOW master, so nothing triggers it
  externally. Use the serial command **`ota self`** (or `ota center`) — it runs
  `ui_manager_suspend()` → `display_pause_for_ota()` → `opendash_bt_ota_enter()`,
  then reboots when the transfer completes.

From the desktop, push the built image with the Python client:

```bash
python3 ble_ota.py --device "OpenDash-CENTER" \
    --chunk-size 512 --connect-retries 6 \
    center/build/opendash_center.bin
```

The center image is ~3.5 MB, so use 512-byte chunks and a generous client
timeout. If the link drops, re-run the command — the client resumes from the
`0xFF04` offset character instead of re-erasing. Full protocol, CLI, and
troubleshooting (including the center's task-WDT fix) live in
[`../BLE_OTA.md`](../BLE_OTA.md); the GATT layout is defined in
[`../common/include/opendash_bt_ota.h`](../common/include/opendash_bt_ota.h).

## Troubleshooting

### Display not turning on

- Check USB-C power connection
- Verify ESP32-S3 is properly powered
- Check serial output for initialization errors

### Touch not responding

- Ensure GT911 touch controller is properly initialized
- Check I2C connections to touch controller
- Verify touch interrupt GPIO is configured

### Build errors

```bash
# Clean build artifacts
idf.py fullclean

# Reconfigure and rebuild
idf.py set-target esp32s3
idf.py build
```

## Display Quality Tuning

The display configuration has been carefully tuned to eliminate visual artifacts and ensure crisp rendering. These settings are **critical** for a comfortable viewing experience — incorrect values can cause eye strain and headaches.

### Current Optimized Settings

| Parameter | Value | Notes |
|-----------|-------|-------|
| Pixel Clock | 16 MHz | Waveshare official library value |
| Bounce Buffer | 20 lines | Eliminates PSRAM-related artifacts |
| Font BPP | 4-bit | Best balance for RGB565 displays |
| Timing (H/V) | 4/8/8 | ST7262 datasheet typical values |

### Common Display Issues

| Symptom | Likely Cause | Solution |
|---------|-------------|----------|
| Stripe artifacts / visual "hum" | PSRAM bandwidth | Increase bounce buffer, decrease pixel clock |
| Blurry fonts | Wrong font BPP | Use 4-bit BPP (not 8-bit) |
| Missing symbols (°, ±) | Character range | Update font_config.json range to include 0xB0,0xB1 |
| Display drift on reset | Timing mismatch | Verify pclk_active_neg = true |

### Modifying Display Settings

**WARNING:** Only modify these if you understand RGB LCD timing!

1. Edit `main/display_init.c` — see the header comments for guidance
2. Key defines: `LCD_PIXEL_CLOCK_HZ`, `LCD_BOUNCE_BUFFER_SIZE`
3. Rebuild: `idf.py build && idf.py flash`

### Modifying Fonts

See [`../common/fonts/README.md`](../common/fonts/README.md) for font configuration. Key points:

```bash
cd ../common/fonts
# Edit font_config.json (change sizes, bpp, range, etc.)
python3 convert_fonts.py --force   # REQUIRED to regenerate fonts
cd ../../center
idf.py reconfigure && idf.py build
```

## Next Steps

- **Per-node display config editor UI** — point-and-click PID/slot assignment
  (Phase 2 live-apply; see PER_NODE_DISPLAY_CONFIG_SPEC.md).
- **Full-fleet BLE OTA hardening** — POD1/POD2 recipe + a 10 s per-node
  `ota <node>` lockout in `espnow_master.c` to defeat the double-tap race.
- **Inverse-rotate touch input** for the 180° mount, so the touchscreen lines
  up with the rotated UI (currently cycle screens with the BOOT button).

> **Already done:** BLE OTA works both ways (center pushes to slaves; `ota self`
> updates the center). 180° dash-mount rotation (UI + splash) is in. See the
> sections above and [`../BLE_OTA.md`](../BLE_OTA.md).

## License

See main repository README for license information.

---

**OpenDash Center Display** — Built for racers, by racers. 🏎️💨
