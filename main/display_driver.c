/**
 * Display Driver Implementation for ST7701S RGB Panel
 */

#include "display_driver.h"
#include "board_config.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG = "display";

static esp_lcd_panel_handle_t panel_handle = NULL;
static lv_disp_t *lvgl_disp = NULL;
static lv_disp_draw_buf_t disp_buf;
static lv_disp_drv_t disp_drv;
static SemaphoreHandle_t lvgl_mux = NULL;

#define LVGL_TICK_PERIOD_MS 2
#define LVGL_TASK_PRIORITY  4
#define LVGL_TASK_STACK     4096

/* ST7701S Initialization Commands */
static const uint8_t st7701_init_cmds[] = {
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x10,
    0xC0, 2, 0x3B, 0x00,
    0xC1, 2, 0x0D, 0x02,
    0xC2, 2, 0x31, 0x05,
    0xCD, 1, 0x00,
    
    // Positive Voltage Gamma Control
    0xB0, 16, 0x00, 0x11, 0x18, 0x0E, 0x11, 0x06, 0x07, 0x08,
              0x07, 0x22, 0x04, 0x12, 0x0F, 0xAA, 0x31, 0x18,
    
    // Negative Voltage Gamma Control
    0xB1, 16, 0x00, 0x11, 0x19, 0x0E, 0x12, 0x07, 0x08, 0x08,
              0x08, 0x22, 0x04, 0x11, 0x11, 0xA9, 0x32, 0x18,
    
    // PAGE1
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x11,
    0xB0, 1, 0x60,
    0xB1, 1, 0x32,
    0xB2, 1, 0x07,
    0xB3, 1, 0x80,
    0xB5, 1, 0x49,
    0xB7, 1, 0x85,
    0xB8, 1, 0x21,
    0xC1, 1, 0x78,
    0xC2, 1, 0x78,
    
    0xE0, 3, 0x00, 0x1B, 0x02,
    0xE1, 11, 0x08, 0xA0, 0x00, 0x00, 0x07, 0xA0, 0x00, 0x00, 0x00, 0x44, 0x44,
    0xE2, 12, 0x11, 0x11, 0x44, 0x44, 0xED, 0xA0, 0x00, 0x00, 0xEC, 0xA0, 0x00, 0x00,
    0xE3, 4, 0x00, 0x00, 0x11, 0x11,
    0xE4, 2, 0x44, 0x44,
    0xE5, 16, 0x0A, 0xE9, 0xD8, 0xA0, 0x0C, 0xEB, 0xD8, 0xA0,
              0x0E, 0xED, 0xD8, 0xA0, 0x10, 0xEF, 0xD8, 0xA0,
    0xE6, 4, 0x00, 0x00, 0x11, 0x11,
    0xE7, 2, 0x44, 0x44,
    0xE8, 16, 0x09, 0xE8, 0xD8, 0xA0, 0x0B, 0xEA, 0xD8, 0xA0,
              0x0D, 0xEC, 0xD8, 0xA0, 0x0F, 0xEE, 0xD8, 0xA0,
    0xEB, 7, 0x02, 0x00, 0xE4, 0xE4, 0x88, 0x00, 0x40,
    0xEC, 2, 0x3C, 0x00,
    0xED, 16, 0xAB, 0x89, 0x76, 0x54, 0x02, 0xFF, 0xFF, 0xFF,
              0xFF, 0xFF, 0xFF, 0x20, 0x45, 0x67, 0x98, 0xBA,
    
    // VAP & VAN
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,
    0xE5, 1, 0xE4,
    
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,
    0x3A, 1, 0x60,  // RGB666
    
    0x11, 0,  // Sleep out
    0x00, 120,  // Delay 120ms
    
    0x29, 0,  // Display on
    0x00, 20,  // Delay 20ms
};

/* SPI send command to ST7701 */
static void st7701_send_cmd(spi_device_handle_t spi, uint8_t cmd, const uint8_t *data, size_t len)
{
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &cmd,
        .user = (void*)0,  // DC = 0 for command
    };
    spi_device_polling_transmit(spi, &t);
    
    if (len > 0) {
        t.length = len * 8;
        t.tx_buffer = data;
        t.user = (void*)1;  // DC = 1 for data
        spi_device_polling_transmit(spi, &t);
    }
}

/* Initialize ST7701S via SPI */
static void st7701_init_sequence(spi_device_handle_t spi)
{
    size_t i = 0;
    while (i < sizeof(st7701_init_cmds)) {
        uint8_t cmd = st7701_init_cmds[i++];
        uint8_t len = st7701_init_cmds[i++];
        
        if (cmd == 0x00) {
            // Delay command
            vTaskDelay(pdMS_TO_TICKS(len));
        } else {
            st7701_send_cmd(spi, cmd, &st7701_init_cmds[i], len);
            i += len;
        }
    }
}

/* LVGL flush callback */
static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    esp_lcd_panel_draw_bitmap(panel_handle, area->x1, area->y1, 
                               area->x2 + 1, area->y2 + 1, color_map);
    lv_disp_flush_ready(drv);
}

/* LVGL task */
static void lvgl_timer_task(void *arg)
{
    while (1) {
        if (xSemaphoreTake(lvgl_mux, portMAX_DELAY)) {
            lv_timer_handler();
            xSemaphoreGive(lvgl_mux);
        }
        vTaskDelay(pdMS_TO_TICKS(LVGL_TICK_PERIOD_MS));
    }
}

/* Take LVGL mutex */
bool lvgl_lock(int timeout_ms)
{
    return xSemaphoreTake(lvgl_mux, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

/* Release LVGL mutex */
void lvgl_unlock(void)
{
    xSemaphoreGive(lvgl_mux);
}

esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "Initializing ST7701S RGB display");
    
    /* Initialize backlight */
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);
    
    ledc_channel_config_t ledc_channel = {
        .gpio_num = LCD_BL_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ledc_channel_config(&ledc_channel);
    
    /* Initialize SPI for ST7701 commands */
    spi_bus_config_t buscfg = {
        .mosi_io_num = LCD_CMD_MOSI_GPIO,
        .miso_io_num = -1,
        .sclk_io_num = LCD_CMD_SCK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_DISABLED));
    
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = LCD_CMD_CS_GPIO,
        .queue_size = 1,
    };
    
    spi_device_handle_t spi;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi));
    
    /* Send ST7701 init sequence */
    ESP_LOGI(TAG, "Sending ST7701S init sequence");
    st7701_init_sequence(spi);
    
    /* Initialize RGB panel */
    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_PLL160M,
        .timings = {
            .pclk_hz = LCD_PIXEL_CLOCK_HZ,
            .h_res = DISPLAY_WIDTH,
            .v_res = DISPLAY_HEIGHT,
            .hsync_pulse_width = LCD_HSYNC_PULSE_WIDTH,
            .hsync_back_porch = LCD_HSYNC_BACK_PORCH,
            .hsync_front_porch = LCD_HSYNC_FRONT_PORCH,
            .vsync_pulse_width = LCD_VSYNC_PULSE_WIDTH,
            .vsync_back_porch = LCD_VSYNC_BACK_PORCH,
            .vsync_front_porch = LCD_VSYNC_FRONT_PORCH,
            .flags = {
                .hsync_idle_low = 0,
                .vsync_idle_low = 0,
                .de_idle_high = 0,
                .pclk_active_neg = 1,
                .pclk_idle_high = 0,
            },
        },
        .data_width = 16,
        .psram_trans_align = 64,
        .hsync_gpio_num = LCD_HSYNC_GPIO,
        .vsync_gpio_num = LCD_VSYNC_GPIO,
        .de_gpio_num = LCD_DE_GPIO,
        .pclk_gpio_num = LCD_PCLK_GPIO,
        .data_gpio_nums = {
            LCD_B0_GPIO, LCD_B1_GPIO, LCD_B2_GPIO, LCD_B3_GPIO, LCD_B4_GPIO,
            LCD_G0_GPIO, LCD_G1_GPIO, LCD_G2_GPIO, LCD_G3_GPIO, LCD_G4_GPIO, LCD_G5_GPIO,
            LCD_R0_GPIO, LCD_R1_GPIO, LCD_R2_GPIO, LCD_R3_GPIO, LCD_R4_GPIO,
        },
        .disp_gpio_num = -1,
        .on_frame_trans_done = NULL,
        .user_ctx = NULL,
        .flags = {
            .fb_in_psram = 1,
        }
    };
    
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    
    /* Initialize LVGL */
    ESP_LOGI(TAG, "Initializing LVGL");
    lv_init();
    
    /* Create LVGL mutex */
    lvgl_mux = xSemaphoreCreateMutex();
    
    /* Allocate draw buffers */
    static lv_color_t *buf1 = NULL;
    static lv_color_t *buf2 = NULL;
    
    size_t buffer_size = DISPLAY_WIDTH * 40;
    buf1 = heap_caps_malloc(buffer_size * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    buf2 = heap_caps_malloc(buffer_size * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, buffer_size);
    
    /* Register display driver */
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = DISPLAY_WIDTH;
    disp_drv.ver_res = DISPLAY_HEIGHT;
    disp_drv.flush_cb = lvgl_flush_cb;
    disp_drv.draw_buf = &disp_buf;
    lvgl_disp = lv_disp_drv_register(&disp_drv);
    
    /* Start LVGL task */
    xTaskCreate(lvgl_timer_task, "lvgl", LVGL_TASK_STACK, NULL, LVGL_TASK_PRIORITY, NULL);
    
    /* Turn on backlight */
    display_set_backlight(100);
    
    ESP_LOGI(TAG, "Display initialized successfully");
    return ESP_OK;
}

lv_disp_t* display_get_lvgl(void)
{
    return lvgl_disp;
}

void display_set_backlight(uint8_t brightness)
{
    uint32_t duty = (brightness * 255) / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

esp_lcd_panel_handle_t display_get_panel(void)
{
    return panel_handle;
}
