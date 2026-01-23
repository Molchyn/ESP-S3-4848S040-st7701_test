/**
 * Display Driver for ST7701S RGB Panel
 * Uses ESP-IDF esp_lcd_rgb_panel API
 */

#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the ST7701S display
 * @return ESP_OK on success
 */
esp_err_t display_init(void);

/**
 * @brief Get LVGL display object
 * @return Pointer to LVGL display
 */
lv_disp_t* display_get_lvgl(void);

/**
 * @brief Set backlight brightness
 * @param brightness 0-100 (0=off, 100=full)
 */
void display_set_backlight(uint8_t brightness);

/**
 * @brief Get display panel handle
 * @return Panel handle
 */
esp_lcd_panel_handle_t display_get_panel(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_DRIVER_H */
