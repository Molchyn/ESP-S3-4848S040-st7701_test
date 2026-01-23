/**
 * Touch Driver Implementation for GT911
 */

#include "touch_driver.h"
#include "board_config.h"
#include "esp_log.h"
#include "esp_lcd_touch_gt911.h"
#include "driver/i2c.h"

static const char *TAG = "touch";

static esp_lcd_touch_handle_t touch_handle = NULL;
static lv_indev_t *touch_indev = NULL;
static lv_indev_drv_t indev_drv;

extern bool lvgl_lock(int timeout_ms);
extern void lvgl_unlock(void);

/* LVGL touch read callback */
static void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint16_t touchpad_x[1] = {0};
    uint16_t touchpad_y[1] = {0};
    uint8_t touchpad_cnt = 0;
    
    /* Read touch points */
    esp_lcd_touch_read_data(touch_handle);
    
    bool touched = esp_lcd_touch_get_coordinates(touch_handle, touchpad_x, touchpad_y, NULL, &touchpad_cnt, 1);
    
    if (touched && touchpad_cnt > 0) {
        data->point.x = touchpad_x[0];
        data->point.y = touchpad_y[0];
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

esp_err_t touch_init(void)
{
    ESP_LOGI(TAG, "Initializing GT911 touch controller");
    
    /* Initialize I2C for touch */
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOUCH_I2C_SDA_GPIO,
        .scl_io_num = TOUCH_I2C_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = TOUCH_I2C_FREQ,
    };
    
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &i2c_conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0));
    
    /* Configure GT911 */
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t io_config = {
        .dev_addr = TOUCH_I2C_ADDR,
        .control_phase_bytes = 1,
        .dc_bit_offset = 0,
        .lcd_cmd_bits = 16,
        .lcd_param_bits = 8,
        .flags = {
            .disable_control_phase = 1,
        }
    };
    
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_NUM_0, &io_config, &io_handle));
    
    /* Create GT911 touch handle */
    esp_lcd_touch_config_t touch_cfg = {
        .x_max = DISPLAY_WIDTH,
        .y_max = DISPLAY_HEIGHT,
        .rst_gpio_num = TOUCH_I2C_RST_GPIO,
        .int_gpio_num = TOUCH_I2C_INT_GPIO,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(io_handle, &touch_cfg, &touch_handle));
    
    /* Register with LVGL */
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read_cb;
    touch_indev = lv_indev_drv_register(&indev_drv);
    
    ESP_LOGI(TAG, "GT911 touch initialized successfully");
    return ESP_OK;
}

lv_indev_t* touch_get_indev(void)
{
    return touch_indev;
}
