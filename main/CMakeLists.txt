idf_component_register(
    SRCS 
        "main.c"
        "display_driver.c"
        "touch_driver.c"
        "sensor_driver.c"
        "motor_driver.c"
        "pid_controller.c"
        "web_server.c"
        "serial_commands.c"
        "nvs_storage.c"
        "ui_manager.c"
    INCLUDE_DIRS 
        "."
    REQUIRES 
        driver
        esp_lcd
        esp_http_server
        nvs_flash
        esp_wifi
        esp_netif
        esp_timer
        lvgl
        fatfs
)

# Add LVGL component
target_compile_definitions(${COMPONENT_LIB} PUBLIC 
    LV_CONF_INCLUDE_SIMPLE
)
