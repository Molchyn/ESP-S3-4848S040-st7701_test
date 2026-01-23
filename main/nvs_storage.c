/**
 * NVS Storage Implementation
 */

#include "nvs_storage.h"
#include "board_config.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG = "nvs";
static const char *NVS_NAMESPACE = "chamber_cfg";

/* Configuration structure */
typedef struct {
    float setpoint;
    float kp;
    float ki;
    float kd;
    uint32_t magic;
} config_t;

static config_t config = {
    .setpoint = DEFAULT_SETPOINT,
    .kp = DEFAULT_KP,
    .ki = DEFAULT_KI,
    .kd = DEFAULT_KD,
    .magic = 0xC0DEBABE
};

esp_err_t nvs_storage_init(void)
{
    ESP_LOGI(TAG, "Initializing NVS");
    
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "Erasing NVS flash");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "NVS initialized");
    return ESP_OK;
}

esp_err_t nvs_load_config(void)
{
    nvs_handle_t handle;
    esp_err_t ret;
    
    ret = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "No saved config found, using defaults");
        return ESP_ERR_NOT_FOUND;
    }
    
    /* Read config blob */
    size_t required_size = sizeof(config_t);
    ret = nvs_get_blob(handle, "config", &config, &required_size);
    
    if (ret == ESP_OK && config.magic == 0xC0DEBABE) {
        ESP_LOGI(TAG, "Loaded config: Setpoint=%.2f, Kp=%.2f, Ki=%.2f, Kd=%.2f",
                 config.setpoint, config.kp, config.ki, config.kd);
    } else {
        ESP_LOGW(TAG, "Invalid config, using defaults");
        ret = ESP_ERR_INVALID_CRC;
    }
    
    nvs_close(handle);
    return ret;
}

esp_err_t nvs_save_config(void)
{
    nvs_handle_t handle;
    esp_err_t ret;
    
    ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS for writing");
        return ret;
    }
    
    config.magic = 0xC0DEBABE;
    
    ret = nvs_set_blob(handle, "config", &config, sizeof(config_t));
    if (ret == ESP_OK) {
        ret = nvs_commit(handle);
        ESP_LOGI(TAG, "Config saved: Setpoint=%.2f, Kp=%.2f, Ki=%.2f, Kd=%.2f",
                 config.setpoint, config.kp, config.ki, config.kd);
    } else {
        ESP_LOGE(TAG, "Failed to save config");
    }
    
    nvs_close(handle);
    return ret;
}

float nvs_get_setpoint(void)
{
    return config.setpoint;
}

void nvs_set_setpoint(float setpoint)
{
    config.setpoint = setpoint;
}

void nvs_get_pid_params(float *kp, float *ki, float *kd)
{
    if (kp) *kp = config.kp;
    if (ki) *ki = config.ki;
    if (kd) *kd = config.kd;
}

void nvs_set_pid_params(float kp, float ki, float kd)
{
    config.kp = kp;
    config.ki = ki;
    config.kd = kd;
}
