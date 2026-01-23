/**
 * Motor Driver for LOLIN HR8833 I2C Motor Driver
 */

#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize HR8833 motor driver
 * @return ESP_OK on success
 */
esp_err_t motor_init(void);

/**
 * @brief Set motor power
 * @param power -15000 to +15000 (negative=reverse, positive=forward)
 */
void motor_set_power(int16_t power);

/**
 * @brief Stop motor
 */
void motor_stop(void);

/**
 * @brief Get current motor power setting
 * @return Current power value
 */
int16_t motor_get_power(void);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_DRIVER_H */
