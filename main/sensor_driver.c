/**
 * Temperature Sensor Driver Implementation for DS18B20
 * Non-blocking OneWire implementation
 */

#include "sensor_driver.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "sensors";

/* OneWire timing (microseconds) */
#define OW_RESET_LOW      480
#define OW_RESET_WAIT     70
#define OW_RESET_RELEASE  410
#define OW_WRITE_0_LOW    60
#define OW_WRITE_1_LOW    6
#define OW_WRITE_RELEASE  10
#define OW_READ_LOW       6
#define OW_READ_WAIT      9
#define OW_READ_RELEASE   55

/* DS18B20 Commands */
#define DS18B20_SKIP_ROM        0xCC
#define DS18B20_CONVERT_T       0x44
#define DS18B20_READ_SCRATCHPAD 0xBE
#define DS18B20_MATCH_ROM       0x55

/* Sensor state */
static uint64_t sensor_addrs[2];
static int sensor_count = 0;
static float temp_inlet = 25.0f;
static float temp_outlet = 25.0f;
static bool sensors_ready = false;
static esp_timer_handle_t conversion_timer = NULL;

/* OneWire low-level functions */
static inline void ow_set_low(void)
{
    gpio_set_direction(ONEWIRE_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(ONEWIRE_GPIO, 0);
}

static inline void ow_set_high(void)
{
    gpio_set_direction(ONEWIRE_GPIO, GPIO_MODE_INPUT);
}

static inline uint8_t ow_read_bit(void)
{
    return gpio_get_level(ONEWIRE_GPIO);
}

static void ow_delay_us(uint32_t us)
{
    esp_rom_delay_us(us);
}

/* OneWire reset */
static bool ow_reset(void)
{
    ow_set_low();
    ow_delay_us(OW_RESET_LOW);
    ow_set_high();
    ow_delay_us(OW_RESET_WAIT);
    
    bool present = !ow_read_bit();
    ow_delay_us(OW_RESET_RELEASE);
    
    return present;
}

/* OneWire write bit */
static void ow_write_bit(uint8_t bit)
{
    if (bit) {
        ow_set_low();
        ow_delay_us(OW_WRITE_1_LOW);
        ow_set_high();
        ow_delay_us(OW_WRITE_0_LOW - OW_WRITE_1_LOW + OW_WRITE_RELEASE);
    } else {
        ow_set_low();
        ow_delay_us(OW_WRITE_0_LOW);
        ow_set_high();
        ow_delay_us(OW_WRITE_RELEASE);
    }
}

/* OneWire read bit */
static uint8_t ow_read_bit_internal(void)
{
    ow_set_low();
    ow_delay_us(OW_READ_LOW);
    ow_set_high();
    ow_delay_us(OW_READ_WAIT);
    
    uint8_t bit = ow_read_bit();
    ow_delay_us(OW_READ_RELEASE);
    
    return bit;
}

/* OneWire write byte */
static void ow_write_byte(uint8_t byte)
{
    for (int i = 0; i < 8; i++) {
        ow_write_bit(byte & 0x01);
        byte >>= 1;
    }
}

/* OneWire read byte */
static uint8_t ow_read_byte(void)
{
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        byte >>= 1;
        if (ow_read_bit_internal()) {
            byte |= 0x80;
        }
    }
    return byte;
}

/* Search for devices on OneWire bus */
static int ow_search_devices(uint64_t *addrs, int max_devices)
{
    int count = 0;
    uint64_t addr = 0;
    int last_discrepancy = 0;
    
    while (count < max_devices) {
        if (!ow_reset()) {
            break;
        }
        
        ow_write_byte(0xF0);  // Search ROM command
        
        int last_zero = 0;
        addr = 0;
        
        for (int bit_pos = 1; bit_pos <= 64; bit_pos++) {
            uint8_t bit = ow_read_bit_internal();
            uint8_t cbit = ow_read_bit_internal();
            
            if (bit && cbit) {
                // No devices
                return count;
            }
            
            uint8_t search_direction;
            if (!bit && !cbit) {
                // Discrepancy
                if (bit_pos == last_discrepancy) {
                    search_direction = 1;
                } else if (bit_pos > last_discrepancy) {
                    search_direction = 0;
                } else {
                    search_direction = (addr >> (bit_pos - 1)) & 0x01;
                }
                
                if (search_direction == 0) {
                    last_zero = bit_pos;
                }
            } else {
                search_direction = bit;
            }
            
            if (search_direction) {
                addr |= (1ULL << (bit_pos - 1));
            }
            
            ow_write_bit(search_direction);
        }
        
        addrs[count++] = addr;
        
        if (last_zero == 0) {
            break;
        }
        
        last_discrepancy = last_zero;
    }
    
    return count;
}

/* Read temperature from specific sensor */
static float read_temperature(uint64_t addr)
{
    uint8_t scratchpad[9];
    
    if (!ow_reset()) {
        return -127.0f;
    }
    
    /* Select device */
    ow_write_byte(DS18B20_MATCH_ROM);
    for (int i = 0; i < 8; i++) {
        ow_write_byte((addr >> (i * 8)) & 0xFF);
    }
    
    /* Read scratchpad */
    ow_write_byte(DS18B20_READ_SCRATCHPAD);
    for (int i = 0; i < 9; i++) {
        scratchpad[i] = ow_read_byte();
    }
    
    /* Calculate temperature */
    int16_t raw = (scratchpad[1] << 8) | scratchpad[0];
    return (float)raw / 16.0f;
}

/* Conversion timer callback */
static void conversion_timer_callback(void *arg)
{
    if (sensor_count >= 2) {
        temp_inlet = read_temperature(sensor_addrs[0]);
        temp_outlet = read_temperature(sensor_addrs[1]);
        sensors_ready = true;
    }
    
    /* Start next conversion */
    if (ow_reset()) {
        ow_write_byte(DS18B20_SKIP_ROM);
        ow_write_byte(DS18B20_CONVERT_T);
    }
}

esp_err_t sensors_init(void)
{
    ESP_LOGI(TAG, "Initializing DS18B20 sensors");
    
    /* Configure GPIO */
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << ONEWIRE_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    /* Search for devices */
    vTaskDelay(pdMS_TO_TICKS(100));
    sensor_count = ow_search_devices(sensor_addrs, 2);
    
    ESP_LOGI(TAG, "Found %d DS18B20 sensor(s)", sensor_count);
    
    for (int i = 0; i < sensor_count; i++) {
        ESP_LOGI(TAG, "Sensor %d: 0x%llx", i, sensor_addrs[i]);
    }
    
    if (sensor_count < 2) {
        ESP_LOGW(TAG, "Expected 2 sensors, found %d", sensor_count);
    }
    
    /* Create periodic timer for conversions */
    esp_timer_create_args_t timer_args = {
        .callback = conversion_timer_callback,
        .name = "temp_conversion"
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &conversion_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(conversion_timer, TEMP_SAMPLE_MS * 1000));
    
    /* Start first conversion */
    if (ow_reset()) {
        ow_write_byte(DS18B20_SKIP_ROM);
        ow_write_byte(DS18B20_CONVERT_T);
    }
    
    ESP_LOGI(TAG, "Sensor driver initialized");
    return ESP_OK;
}

void sensors_start_conversion(void)
{
    if (ow_reset()) {
        ow_write_byte(DS18B20_SKIP_ROM);
        ow_write_byte(DS18B20_CONVERT_T);
    }
}

float sensors_get_inlet_temp(void)
{
    return temp_inlet;
}

float sensors_get_outlet_temp(void)
{
    return temp_outlet;
}

float sensors_get_avg_temp(void)
{
    return (temp_inlet + temp_outlet) / 2.0f;
}

bool sensors_is_ready(void)
{
    return sensors_ready;
}
