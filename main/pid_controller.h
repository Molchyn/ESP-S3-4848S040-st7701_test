/**
 * PID Controller for Temperature Regulation
 */

#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize PID controller
 */
void pid_init(void);

/**
 * @brief Compute PID output
 * @param input Current process variable (temperature)
 * @return PID output value
 */
int16_t pid_compute(float input);

/**
 * @brief Set PID setpoint
 * @param setpoint Target value
 */
void pid_set_setpoint(float setpoint);

/**
 * @brief Get PID setpoint
 * @return Current setpoint
 */
float pid_get_setpoint(void);

/**
 * @brief Set PID tuning parameters
 * @param kp Proportional gain
 * @param ki Integral gain
 * @param kd Derivative gain
 */
void pid_set_tuning(float kp, float ki, float kd);

/**
 * @brief Get PID tuning parameters
 * @param kp Output proportional gain
 * @param ki Output integral gain
 * @param kd Output derivative gain
 */
void pid_get_tuning(float *kp, float *ki, float *kd);

/**
 * @brief Enable/disable PID controller
 * @param enable true to enable, false to disable
 */
void pid_set_enabled(bool enable);

/**
 * @brief Check if PID is enabled
 * @return true if enabled
 */
bool pid_is_enabled(void);

/**
 * @brief Reset PID controller (clear integral, derivative)
 */
void pid_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* PID_CONTROLLER_H */
