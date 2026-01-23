/**
 * PID Controller Implementation
 */

#include "pid_controller.h"
#include "board_config.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "pid";

/* PID state */
static float setpoint = DEFAULT_SETPOINT;
static float kp = DEFAULT_KP;
static float ki = DEFAULT_KI;
static float kd = DEFAULT_KD;
static float integral = 0.0f;
static float prev_error = 0.0f;
static int64_t last_time = 0;
static bool enabled = false;

void pid_init(void)
{
    setpoint = DEFAULT_SETPOINT;
    kp = DEFAULT_KP;
    ki = DEFAULT_KI;
    kd = DEFAULT_KD;
    integral = 0.0f;
    prev_error = 0.0f;
    last_time = esp_timer_get_time();
    enabled = false;
    
    ESP_LOGI(TAG, "PID initialized: Kp=%.2f, Ki=%.2f, Kd=%.2f, Setpoint=%.2f",
             kp, ki, kd, setpoint);
}

int16_t pid_compute(float input)
{
    if (!enabled) {
        return 0;
    }
    
    int64_t now = esp_timer_get_time();
    float dt = (now - last_time) / 1000000.0f;  // Convert to seconds
    
    if (dt < 0.001f) {
        // Too soon, return previous output
        return 0;
    }
    
    /* Calculate error */
    float error = setpoint - input;
    
    /* Proportional term */
    float p_term = kp * error;
    
    /* Integral term */
    integral += error * dt;
    
    /* Anti-windup: limit integral */
    float max_integral = TEC_MAX_POWER / ki;
    if (integral > max_integral) integral = max_integral;
    if (integral < -max_integral) integral = -max_integral;
    
    float i_term = ki * integral;
    
    /* Derivative term */
    float derivative = (error - prev_error) / dt;
    float d_term = kd * derivative;
    
    /* Calculate output */
    float output = p_term + i_term + d_term;
    
    /* Constrain output */
    if (output > TEC_MAX_POWER) output = TEC_MAX_POWER;
    if (output < TEC_MIN_POWER) output = TEC_MIN_POWER;
    
    /* Update state */
    prev_error = error;
    last_time = now;
    
    ESP_LOGD(TAG, "PID: err=%.2f, P=%.1f, I=%.1f, D=%.1f, out=%.1f",
             error, p_term, i_term, d_term, output);
    
    return (int16_t)output;
}

void pid_set_setpoint(float new_setpoint)
{
    setpoint = new_setpoint;
    ESP_LOGI(TAG, "Setpoint changed to %.2f", setpoint);
}

float pid_get_setpoint(void)
{
    return setpoint;
}

void pid_set_tuning(float new_kp, float new_ki, float new_kd)
{
    kp = new_kp;
    ki = new_ki;
    kd = new_kd;
    
    ESP_LOGI(TAG, "PID tuning updated: Kp=%.2f, Ki=%.2f, Kd=%.2f", kp, ki, kd);
}

void pid_get_tuning(float *out_kp, float *out_ki, float *out_kd)
{
    if (out_kp) *out_kp = kp;
    if (out_ki) *out_ki = ki;
    if (out_kd) *out_kd = kd;
}

void pid_set_enabled(bool enable)
{
    if (enable && !enabled) {
        /* Reset when enabling */
        pid_reset();
    }
    
    enabled = enable;
    ESP_LOGI(TAG, "PID %s", enabled ? "enabled" : "disabled");
}

bool pid_is_enabled(void)
{
    return enabled;
}

void pid_reset(void)
{
    integral = 0.0f;
    prev_error = 0.0f;
    last_time = esp_timer_get_time();
    
    ESP_LOGI(TAG, "PID reset");
}
