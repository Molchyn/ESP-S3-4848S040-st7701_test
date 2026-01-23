/**
 * Motor Driver Implementation for LOLIN HR8833
 */

#include "motor_driver.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/i2c.h"
#include <math.h>

static const char *TAG = "motor";

/* HR8833 I2C Registers */
#define HR8833_REG_PRODUCT_ID   0x00
#define HR8833_REG_VERSION      0x01
#define HR8833_REG_STATUS       0x04
#define HR8833_REG_DUTY         0x12
#define HR8833_REG_FREQUENCY    0x14
#define HR8833_REG_CHANGE_ADDR  0x1F

/* Motor status values */
#define MOTOR_STATUS_STOP       0x00
#define MOTOR_STATUS_CW         0x01  // Clockwise (forward)
#define MOTOR_STATUS_CCW        0x02  // Counter-clockwise (reverse)
#define MOTOR_STATUS_STANDBY    0x04
#define MOTOR_STATUS_BRAKE      0x03

static int16_t current_power = 0;

/* I2C write register */
static esp_err_t hr8833_write_reg(uint8_t reg, uint8_t value)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MOTOR_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, value, true);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_1, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    
    return ret;
}

/* I2C read register */
static esp_err_t hr8833_read_reg(uint8_t reg, uint8_t *value)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MOTOR_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MOTOR_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read_byte(cmd, value, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_1, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    
    return ret;
}

/* Set motor status (direction) */
static esp_err_t hr8833_set_status(uint8_t status)
{
    return hr8833_write_reg(HR8833_REG_STATUS, status);
}

/* Set motor duty cycle (0-100%) */
static esp_err_t hr8833_set_duty(uint8_t duty)
{
    duty = (duty > 100) ? 100 : duty;
    return hr8833_write_reg(HR8833_REG_DUTY, duty);
}

esp_err_t motor_init(void)
{
    ESP_LOGI(TAG, "Initializing HR8833 motor driver");
    
    /* Initialize I2C bus */
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = MOTOR_I2C_SDA_GPIO,
        .scl_io_num = MOTOR_I2C_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = MOTOR_I2C_FREQ,
    };
    
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_1, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_1, I2C_MODE_MASTER, 0, 0, 0));
    
    /* Read product ID */
    uint8_t product_id = 0;
    uint8_t version = 0;
    
    esp_err_t ret = hr8833_read_reg(HR8833_REG_PRODUCT_ID, &product_id);
    if (ret == ESP_OK) {
        hr8833_read_reg(HR8833_REG_VERSION, &version);
        ESP_LOGI(TAG, "HR8833 detected: Product ID=0x%02X, Version=0x%02X", product_id, version);
    } else {
        ESP_LOGW(TAG, "Failed to communicate with HR8833, continuing anyway");
    }
    
    /* Stop motor on init */
    motor_stop();
    
    ESP_LOGI(TAG, "Motor driver initialized");
    return ESP_OK;
}

void motor_set_power(int16_t power)
{
    /* Constrain power to valid range */
    if (power > TEC_MAX_POWER) power = TEC_MAX_POWER;
    if (power < TEC_MIN_POWER) power = TEC_MIN_POWER;
    
    current_power = power;
    
    if (power > 0) {
        /* Forward direction (CW) */
        uint8_t duty = (uint8_t)((power * 100) / TEC_MAX_POWER);
        hr8833_set_status(MOTOR_STATUS_CW);
        hr8833_set_duty(duty);
        ESP_LOGD(TAG, "Motor CW: duty=%d%%", duty);
    } else if (power < 0) {
        /* Reverse direction (CCW) */
        uint8_t duty = (uint8_t)(((-power) * 100) / TEC_MAX_POWER);
        hr8833_set_status(MOTOR_STATUS_CCW);
        hr8833_set_duty(duty);
        ESP_LOGD(TAG, "Motor CCW: duty=%d%%", duty);
    } else {
        /* Stop */
        hr8833_set_status(MOTOR_STATUS_STOP);
        hr8833_set_duty(0);
        ESP_LOGD(TAG, "Motor STOP");
    }
}

void motor_stop(void)
{
    motor_set_power(0);
}

int16_t motor_get_power(void)
{
    return current_power;
}
