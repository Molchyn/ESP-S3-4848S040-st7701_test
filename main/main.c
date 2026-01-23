/**
 * Main Application for ESP32-4848S040C_I Chamber Controller
 * ESP-IDF Implementation with ST7701S Display, GT911 Touch, DS18B20 Sensors,
 * HR8833 Motor Driver, PID Control, LVGL UI, and Web Server
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#include "board_config.h"
#include "display_driver.h"
#include "touch_driver.h"
#include "sensor_driver.h"
#include "motor_driver.h"
#include "pid_controller.h"
#include "web_server.h"
#include "serial_commands.h"
#include "nvs_storage.h"
#include "ui_manager.h"

static const char *TAG = "main";

/* WiFi Configuration - Update these for your network */
#define WIFI_SSID      "YourSSID"
#define WIFI_PASSWORD  "YourPassword"

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi disconnected, reconnecting...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "WiFi connected, IP: " IPSTR, IP2STR(&event->ip_info.ip));
        web_server_start();
    }
}

static void wifi_init(void)
{
    ESP_LOGI(TAG, "Initializing WiFi");
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));
    
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi initialized");
}

/* Control task - runs PID controller */
static void control_task(void *pvParameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(1000);  // 1Hz control loop
    
    while (1) {
        vTaskDelayUntil(&last_wake_time, period);
        
        if (pid_is_enabled()) {
            float temp_avg = sensors_get_avg_temp();
            int16_t output = pid_compute(temp_avg);
            motor_set_power(output);
            
            ESP_LOGI(TAG, "PID: T=%.1f°C, Out=%d", temp_avg, output);
        }
    }
}

/* UI update task */
static void ui_update_task(void *pvParameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(200);  // 5Hz UI update
    
    while (1) {
        vTaskDelayUntil(&last_wake_time, period);
        ui_update();
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "ESP32-4848S040 Chamber Controller");
    ESP_LOGI(TAG, "ESP-IDF Version");
    ESP_LOGI(TAG, "========================================");
    
    /* Initialize NVS */
    ESP_LOGI(TAG, "Initializing NVS...");
    ESP_ERROR_CHECK(nvs_storage_init());
    
    /* Load configuration */
    ESP_LOGI(TAG, "Loading configuration...");
    if (nvs_load_config() == ESP_OK) {
        float kp, ki, kd;
        nvs_get_pid_params(&kp, &ki, &kd);
        pid_set_tuning(kp, ki, kd);
        pid_set_setpoint(nvs_get_setpoint());
    }
    
    /* Initialize display */
    ESP_LOGI(TAG, "Initializing display...");
    ESP_ERROR_CHECK(display_init());
    
    /* Initialize touch */
    ESP_LOGI(TAG, "Initializing touch...");
    ESP_ERROR_CHECK(touch_init());
    
    /* Initialize sensors */
    ESP_LOGI(TAG, "Initializing temperature sensors...");
    ESP_ERROR_CHECK(sensors_init());
    
    /* Initialize motor driver */
    ESP_LOGI(TAG, "Initializing motor driver...");
    ESP_ERROR_CHECK(motor_init());
    
    /* Initialize PID controller */
    ESP_LOGI(TAG, "Initializing PID controller...");
    pid_init();
    
    /* Initialize UI */
    ESP_LOGI(TAG, "Initializing UI...");
    ui_init();
    
    /* Initialize web server */
    ESP_LOGI(TAG, "Initializing web server...");
    ESP_ERROR_CHECK(web_server_init());
    
    /* Initialize WiFi (optional - comment out if not using) */
    #ifdef CONFIG_ENABLE_WIFI
    wifi_init();
    #endif
    
    /* Initialize serial commands */
    serial_commands_init();
    
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Initialization complete!");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Type 'help' for serial commands");
    ESP_LOGI(TAG, "Controller is STOPPED - use 'start' to begin");
    
    /* Start control task */
    xTaskCreate(control_task, "control", 4096, NULL, 5, NULL);
    
    /* Start UI update task */
    xTaskCreate(ui_update_task, "ui_update", 4096, NULL, 4, NULL);
    
    /* Main loop - process serial commands */
    while (1) {
        serial_commands_process();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
