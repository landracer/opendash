/* Licensed under Sovereign Individual License v1.0 — see LICENSE file */
/**
 * @file ui_manager.h
 * @brief OpenDash Center Display — UI Manager
 *
 * Manages the LVGL user interface, including:
 * - Multi-screen layouts with swipe/button navigation
 * - Data point widgets (gauges, numeric displays, bars)
 * - Warning boxes with red/orange flashing alerts
 * - Touch event handling and screen transitions
 */

#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "esp_err.h"
#include "opendash_display_config.h"
#include "opendash_layout.h"
#include "espnow_master.h"
#include "start_sequencer.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Warning severity levels for visual indicators
 */
typedef enum {
    OPENDASH_WARNING_NONE    = 0,   /**< No warning */
    OPENDASH_WARNING_CAUTION = 1,   /**< Caution (orange flash) */
    OPENDASH_WARNING_CRITICAL = 2,  /**< Critical (red flash) */
} opendash_warning_level_t;

/**
 * @brief Display modes for cycling between different dashboard views
 */
typedef enum {
    DISPLAY_MODE_ENGINE = 0,  /**< Engine metrics with RPM arc */
    DISPLAY_MODE_GPS    = 1,  /**< GPS telemetry with speed info */
    DISPLAY_MODE_MD     = 2,  /**< Multidisplay: EGT1-4, O2, MAS, RPM arc */
    DISPLAY_MODE_RELAY  = 3,  /**< Relay control: 7×4 grid of toggle boxes */
    DISPLAY_MODE_BMS    = 4,  /**< BMS data: 5×3 grid of battery/VESC data */
    DISPLAY_MODE_OBD    = 5,  /**< OBD2 data: 5×3 grid of engine PIDs */
    DISPLAY_MODE_CONFIG = 6,  /**< System config: OTA flasher, node status, settings */
    DISPLAY_MODE_COUNT  = 7   /**< Total display modes */
} display_mode_t;

/**
 * @brief Initialize the UI manager.
 *
 * Creates the baseline UI layout with multi-screen support.
 *
 * @param[in] layout  Pointer to the display layout configuration.
 *
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_init(const opendash_display_layout_t *layout);

/**
 * @brief Start the UI rendering task.
 *
 * Starts a FreeRTOS task that continuously calls lv_task_handler()
 * to render the UI and handle animations.
 *
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_start(void);

/* Suspend the LVGL render task for a BLE OTA window (called before
 * opendash_bt_ota_enter()). Mirrors ui_manager_suspend() on the gauge pods. */
void ui_manager_suspend(void);

/**
 * @brief Update a data point value on the display.
 *
 * Updates the displayed value for a given data point ID.
 *
 * @param[in] data_point_id  Data point ID to update.
 * @param[in] value          New value to display.
 */
void ui_manager_update_value(uint16_t data_point_id, float value);

/**
 * @brief Trigger a warning box flash animation.
 *
 * Activates the warning box on the left or right side of the screen
 * with hard red/orange solid color flashing (no transparency bleed).
 *
 * @param[in] position  0 = left side, 1 = right side
 * @param[in] level     OPENDASH_WARNING_CAUTION (orange) or OPENDASH_WARNING_CRITICAL (red)
 * @param[in] message   Optional warning message (displayed in box)
 * @param[in] flash_ms  Duration of flash in milliseconds (0 = continuous until cleared)
 *
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_warning_box_trigger(uint8_t position, 
                                          opendash_warning_level_t level,
                                          const char *message,
                                          uint32_t flash_ms);

/**
 * @brief Clear a warning box.
 *
 * Stops flashing and hides the warning box on the specified side.
 *
 * @param[in] position  0 = left side, 1 = right side
 *
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_warning_box_clear(uint8_t position);

/**
 * @brief Cycle to the next display mode.
 *
 * Cycles through available display modes (ENGINE, GPS, etc).
 * Updates all section labels and status bar to match the new mode.
 * Can be called by boot button press or other input handlers.
 *
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_next_screen(void);

/**
 * @brief Set display mode directly.
 *
 * Switches to a specific display mode and updates all labels.
 *
 * @param[in] mode  Display mode (DISPLAY_MODE_ENGINE, DISPLAY_MODE_GPS, etc)
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if mode out of range.
 */
esp_err_t ui_manager_set_display_mode(display_mode_t mode);

/**
 * @brief Get current active display mode.
 *
 * @return Current display mode index.
 */
uint8_t ui_manager_get_current_screen(void);

/**
 * @brief Update node online/offline status on the CONFIG screen.
 *
 * Call from the ESP-NOW master task after updating node status.
 * Only processes when CONFIG mode is active.
 *
 * @param[in] status  Pointer to current node status.
 */
void ui_manager_update_config_node_status(const espnow_master_node_status_t *status);

/**
 * @brief Refresh the BLE-OTA badge in the status bar.
 *
 * Polls the node_health module for any slave currently advertising
 * OPENDASH_STATUS_FLAG_BLE_OTA. When one is found, a blinking
 * "BT-OTA: <node>" badge appears on the right side of the status bar
 * (visible on every screen). Cleared automatically when no node holds
 * the flag any more. Must be called with LVGL lock held.
 */
void ui_manager_refresh_ota_banner(void);

/**
 * @brief Update relay box visuals from a RELAY_STATUS report.
 *
 * Called from espnow_master when a relay node sends its channel states.
 * Must be called with LVGL lock held.
 *
 * @param[in] node    The relay node that sent the status.
 * @param[in] states  Array of channel states (0=OFF, 1=ON).
 * @param[in] num_ch  Number of channels in the states array.
 */
void ui_manager_update_relay_status(opendash_node_t node, const uint8_t *states, uint8_t num_ch);

/**
 * @brief Update MIL (Check Engine Light) indicator visibility.
 *
 * Call periodically from main loop. When mil_on is true and MIL indicator
 * is enabled in OBD config, shows a blinking "CHECK ENG" badge on all screens.
 *
 * @param[in] mil_on  true if MIL lamp is active (from obd2_flags or MIL frame)
 */
void ui_manager_mil_indicator_update(bool mil_on);

/**
 * @brief Show a power fault notification on the status bar.
 *
 * Called when a relay/MOS node reboots with all channels off but center
 * had a non-zero cached state. Flashes status bar red and shows alert.
 * Auto-clears after 5 seconds. Must be called with LVGL lock held.
 *
 * @param[in] node_name  Human-readable name of the faulted node.
 */
void ui_manager_show_power_fault(const char *node_name);

/**
 * @brief Update the DTC code list on the OBD config screen (if open).
 *
 * @param[in] codes  Array of 6-char DTC code strings (5 chars + null).
 * @param[in] count  Number of DTC codes.
 */
void ui_manager_update_dtc_list(const char codes[][6], uint8_t count);

/**
 * @brief Check if OBD page is enabled in user config.
 * @return true if OBD is enabled in the normal swipe cycle
 */
bool ui_manager_is_obd_enabled(void);

/**
 * @brief Apply a screen layout for the given display mode (persists to NVS).
 *
 * @param[in] mode    Display mode index (DISPLAY_MODE_*).
 * @param[in] layout  Layout to apply.
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_apply_layout(uint8_t mode, const screen_layout_v1_t *layout);

/**
 * @brief Read the active screen layout for the given display mode.
 *
 * @param[in]  mode  Display mode index (DISPLAY_MODE_*).
 * @param[out] out   Populated with the current layout on success.
 * @return ESP_OK on success.
 */
esp_err_t ui_manager_get_layout(uint8_t mode, screen_layout_v1_t *out);

/**
 * @brief Read a cached data point value (value last seen on the wire).
 *
 * Thread-safe; takes the LVGL lock internally. Used by the START ENGINE
 * sequencer to evaluate WAIT_DP steps. Returns false if never received.
 */
bool ui_manager_get_dp(uint16_t id, float *out);

/**
 * @brief Repaint one switch-panel box after a channel-registry edit.
 *
 * Thread-safe (takes the LVGL lock itself). Safe to call before the panel
 * grid exists — the repaint is skipped and the registry stays authoritative.
 */
esp_err_t ui_manager_apply_binding_change(int idx);

/**
 * @brief Sequencer state/progress push (registered into start_sequencer).
 *
 * Called from the sequencer runner task context; takes the LVGL lock itself.
 */
void ui_manager_seq_notify(opendash_seq_state_t state, int step_idx, int step_count);

#ifdef __cplusplus
}
#endif

#endif /* UI_MANAGER_H */
