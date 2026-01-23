/**
 * NVS Storage for Configuration Persistence
 */

#ifndef NVS_STORAGE_H
#define NVS_STORAGE_H

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize NVS storage
 * @return ESP_OK on success
 */
esp_err_t nvs_storage_init(void);

/**
 * @brief Load configuration from NVS
 * @return ESP_OK on success
 */
esp_err_t nvs_load_config(void);

/**
 * @brief Save configuration to NVS
 * @return ESP_OK on success
 */
esp_err_t nvs_save_config(void);

/**
 * @brief Get setpoint from storage
 * @return Setpoint value
 */
float nvs_get_setpoint(void);

/**
 * @brief Set setpoint in storage
 * @param setpoint New setpoint value
 */
void nvs_set_setpoint(float setpoint);

/**
 * @brief Get PID parameters from storage
 * @param kp Output Kp
 * @param ki Output Ki
 * @param kd Output Kd
 */
void nvs_get_pid_params(float *kp, float *ki, float *kd);

/**
 * @brief Set PID parameters in storage
 * @param kp Kp value
 * @param ki Ki value
 * @param kd Kd value
 */
void nvs_set_pid_params(float kp, float ki, float kd);

#ifdef __cplusplus
}
#endif

#endif /* NVS_STORAGE_H */
