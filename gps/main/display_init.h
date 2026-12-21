/* Licensed under Sovereign Individual License v1.0 — see LICENSE file */
/**
 * @file display_init.h
 * @brief OpenDash GPS / Telemetry Unit — Hardware Initialization
 *
 * Hardware: Waveshare ESP32-S3-Touch-AMOLED-1.75
 * Display Controller: CO5300 (QSPI interface)
 * Touch Controller: CST9217 (I2C)
 * Resolution: 466×466 Round AMOLED
 *
 * Direct LVGL + ESP LCD integration (no BSP / esp_lvgl_adapter).
 * The BSP is incompatible with ESP-IDF 6.1-dev.
 */

#ifndef DISPLAY_INIT_H
#define DISPLAY_INIT_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Display dimensions */
#define GPS_LCD_H_RES   466
#define GPS_LCD_V_RES   466

/* ────────────────────────────────────────────────────────────────────────────
 * Display Rotation — Compensate for physical mounting orientation in the dash.
 *
 * 90° is applied in SOFTWARE in lvgl_flush_cb(): each flushed band is transposed
 * into a PSRAM scratch buffer and sent to its rotated, 2-pixel-aligned region.
 * CO5300 has NO HW swap_xy (only mirror_x), so hardware rotation is impossible.
 *
 * ⚠ Do NOT use the LVGL antialiased OBJECT transform (lv_obj_set_style_transform_
 * rotation) for this: on this CO5300/QSPI + PARTIAL + RGB888 build it makes the
 * main screen's first lv_timer_handler() run forever (stuck on splash, IDLE1
 * task-WDT storm). Verified 2026-12-13. display_apply_rotation() is therefore a
 * no-op for the transform; the flush path does the rotation.
 *
 * Set to 0 to disable rotation (content is not rotated). 90 = clockwise (right).
 * ──────────────────────────────────────────────────────────────────────────── */
#ifndef DISPLAY_ROTATION_DEG
#define DISPLAY_ROTATION_DEG  90   /* 90° CW, done in software (lvgl_flush_cb). CO5300 has no HW swap_xy. */
#endif

/**
 * @brief Rotate an LVGL screen root by an arbitrary clockwise angle using
 * LVGL's antialiased object transform.  Used to compensate for the physical
 * dash-mount orientation (GPS ships at 90° CW).  Positive deg = clockwise.
 *
 * Mirrors the proven left/right implementation (verified on hardware).
 * lv_display_set_rotation() turned out to be a silent no-op on this
 * CO5300/QSPI + PARTIAL-mode build (the display stayed at 0°), so the object
 * transform — the same path left/right use for their 120° mount — is used here.
 *
 * @param screen  Screen root object (e.g. the UI's main screen).
 * @param deg     Clockwise degrees (90 = 1/4 turn CW; 0 = off).
 */
void display_apply_rotation(lv_obj_t * screen, int deg);

/**
 * @brief Initialize all display hardware.
 *
 * Performs (in order):
 * 1. I2C master bus init (shared: touch, IMU, GPS, PMU)
 * 2. CO5300 QSPI AMOLED panel init
 * 3. CST9217 touch controller init
 * 4. LVGL display driver + draw buffers + tick timer
 * 5. Boot button + touch reading tasks
 *
 * MUST be called before gps_handler_init() and imu_handler_init()
 * since they obtain the I2C bus handle from display_get_i2c_handle().
 *
 * @return ESP_OK on success.
 */
esp_err_t display_init(void);

/**
 * @brief Get the shared I2C master bus handle.
 *
 * Used by GPS and IMU handlers to add devices on the shared bus.
 *
 * @return I2C master bus handle, or NULL if not initialized.
 */
i2c_master_bus_handle_t display_get_i2c_handle(void);

/**
 * @brief Lock LVGL mutex for thread-safe access.
 * @param timeout_ms Timeout in ms.
 * @return true if acquired.
 */
bool display_lvgl_lock(uint32_t timeout_ms);

/**
 * @brief Unlock LVGL mutex.
 */
void display_lvgl_unlock(void);

/**
 * @brief Get the LVGL display handle.
 */
lv_display_t *display_get_lvgl_disp(void);

/**
 * @brief Set display brightness (0–100%).
 * Brightness via CO5300 register 0x51 (AMOLED, no PWM).
 */
esp_err_t display_set_brightness(uint8_t brightness);

/**
 * @brief Get current brightness level.
 */
uint8_t display_get_brightness(void);

/**
 * @brief Quiesce the CO5300 QSPI AMOLED panel for a BLE OTA window.
 *
 * Blanks the panel (register 0x51) and deletes the panel driver so its QSPI
 * DMA no longer contends with the BT controller's HCI link. Not reversible in
 * this boot — the node reboots at the end of the OTA session.
 * Mirrors display_pause_for_ota() on LEFT/RIGHT.
 */
void display_pause_for_ota(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_INIT_H */
