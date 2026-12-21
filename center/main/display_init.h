/* Licensed under Sovereign Individual License v1.0 — see LICENSE file */
/**
 * @file display_init.h
 * @brief OpenDash Center Display — Hardware Initialization
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-4.3
 * LCD Controller: ST7262 (RGB interface)
 * Touch Controller: GT911 (I2C)
 * Resolution: 800×480 IPS LCD
 */

#ifndef DISPLAY_INIT_H
#define DISPLAY_INIT_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "lvgl.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the display hardware.
 *
 * This function performs the following:
 * 1. Configure the RGB LCD interface
 * 2. Initialize the LCD panel
 * 3. Turn on the backlight
 * 4. Initialize LVGL and register the display driver
 *
 * @return ESP_OK on success, error code on failure.
 */
/* ────────────────────────────────────────────────────────────────────────────
 * Display Rotation — Compensate for physical mounting orientation in the dash.
 * Set to 0, 90, 180, or 270 degrees clockwise.  Center ships at 180° (flipped).
 * Override at build time:  idf.py build -DDISPLAY_ROTATION_DEG=90
 * ──────────────────────────────────────────────────────────────────────────── */
#ifndef DISPLAY_ROTATION_DEG
#define DISPLAY_ROTATION_DEG  180   /* 180 = flipped (dash cluster mount) */
#endif

esp_err_t display_init(void);

/**
 * @brief Rotate an LVGL screen root by an arbitrary angle for dash-mount
 *        orientation, using LVGL's antialiased object transform.
 *
 * Works for any angle (0/90/180/270 or e.g. 120) — not just 0/90/180/270 —
 * and keeps the picture smooth (no blocky nearest-neighbour).  0° clears it.
 * Pivot is the object's center so it rotates in place.  Mirrors the proven
 * left/right implementation (left/main/display_init.c display_apply_rotation).
 *
 * NOTE: use this, NOT lv_display_set_rotation() — the display-level API breaks
 * this DIRECT-mode + double-framebuffer flush path and leaves a blank panel.
 *
 * @param screen The LVGL screen root to rotate.
 * @param deg    Clockwise degrees (0 to clear).
 */
void display_apply_rotation(lv_obj_t * screen, int deg);

/**
 * @brief Lock LVGL mutex for thread-safe access
 *
 * Call this before accessing LVGL functions from multiple tasks.
 *
 * @param timeout_ms Timeout in milliseconds
 * @return true if mutex was acquired, false on timeout
 */
bool display_lvgl_lock(uint32_t timeout_ms);

/**
 * @brief Unlock LVGL mutex
 */
void display_lvgl_unlock(void);

/**
 * @brief Get the LVGL display handle
 *
 * @return Pointer to the LVGL display, or NULL if not initialized
 */
lv_display_t *display_get_lvgl_disp(void);

/**
 * @brief Set display backlight brightness
 *
 * Uses PWM to control backlight level on GPIO2.
 *
 * @param brightness Brightness level 0-100 (0 = off, 100 = max)
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t display_set_brightness(uint8_t brightness);

/**
 * @brief Get current backlight brightness
 *
 * @return Current brightness level 0-100
 */
uint8_t display_get_brightness(void);

/**
 * @brief Get the touch I2C bus handle
 *
 * Used by the SD card logger to access the CH422G IO expander
 * for SD card CS control on the shared I2C bus.
 *
 * @return I2C master bus handle, or NULL if not initialized
 */
i2c_master_bus_handle_t display_get_i2c_bus(void);

/* Live pixel-clock change in Hz (console 'pclk <MHz>'); see the refresh
 * bandwidth note in display_init.c before raising above ~18 MHz. */
esp_err_t display_init_set_pclk(uint32_t freq_hz);

/* Quiesce the panel for a BLE OTA window: blank the backlight and delete the
 * RGB panel so its PSRAM DMA no longer contends with the BLE controller.
 * Mirrors display_pause_for_ota() on the gauge pods. Not reversible in this
 * boot — the node reboots at the end of the OTA session. */
void display_pause_for_ota(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_INIT_H */
