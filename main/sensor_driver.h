/**
 * Temperature Sensor Driver for DS18B20
 */

#ifndef SENSOR_DRIVER_H
#define SENSOR_DRIVER_H

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize DS18B20 temperature sensors
 * @return ESP_OK on success
 */
esp_err_t sensors_init(void);

/**
 * @brief Start temperature conversion (non-blocking)
 */
void sensors_start_conversion(void);

/**
 * @brief Read temperature from inlet sensor
 * @return Temperature in Celsius
 */
float sensors_get_inlet_temp(void);

/**
 * @brief Read temperature from outlet sensor
 * @return Temperature in Celsius
 */
float sensors_get_outlet_temp(void);

/**
 * @brief Get average temperature
 * @return Average temperature in Celsius
 */
float sensors_get_avg_temp(void);

/**
 * @brief Check if sensors are ready
 * @return true if ready
 */
bool sensors_is_ready(void);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DRIVER_H */
