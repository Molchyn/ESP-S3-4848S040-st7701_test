/**
 * Touch Driver for GT911
 */

#ifndef TOUCH_DRIVER_H
#define TOUCH_DRIVER_H

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize GT911 touch controller
 * @return ESP_OK on success
 */
esp_err_t touch_init(void);

/**
 * @brief Get touch input device for LVGL
 * @return Pointer to LVGL input device
 */
lv_indev_t* touch_get_indev(void);

#ifdef __cplusplus
}
#endif

#endif /* TOUCH_DRIVER_H */
