/**
 * LVGL Configuration for ESP32-S3-4848S040
 * Display: ST7701S 480x480 RGB LCD
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/* Memory settings */
#define LV_MEM_CUSTOM 1
#define LV_MEM_SIZE (128 * 1024U)
#define LV_MEM_ADR 0

/* Display resolution */
#define LV_HOR_RES_MAX 480
#define LV_VER_RES_MAX 480

/* Performance settings */
#define LV_USE_PERF_MONITOR 1
#define LV_DISP_DEF_REFR_PERIOD 30

/* Font settings */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 1

/* Widget support */
#define LV_USE_BTN 1
#define LV_USE_LABEL 1
#define LV_USE_SLIDER 1
#define LV_USE_CHART 1
#define LV_USE_ARC 1
#define LV_USE_TEXTAREA 1
#define LV_USE_KEYBOARD 1
#define LV_USE_DROPDOWN 1
#define LV_USE_BTNMATRIX 1
#define LV_USE_MSGBOX 1
#define LV_USE_SPINNER 1

/* Chart configuration */
#define LV_USE_CHART 1

/* Theme support */
#define LV_USE_THEME_DEFAULT 1

/* Input device */
#define LV_USE_INDEV_TOUCH 1

/* Tick interface */
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "freertos/FreeRTOS.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (xTaskGetTickCount() * portTICK_PERIOD_MS)

/* Enable printf for debugging */
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_INFO
#define LV_LOG_PRINTF 1

#endif /* LV_CONF_H */
