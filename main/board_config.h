/**
 * Board Configuration for ESP32-4848S040C_I
 * ST7701S RGB Display with GT911 Touch, DS18B20 Sensors, HR8833 Motor Driver
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdint.h>

/* ===============================================
   DISPLAY CONFIGURATION - ST7701S RGB Panel
   =============================================== */
#define DISPLAY_WIDTH         480
#define DISPLAY_HEIGHT        480

/* ST7701S Command Interface (SPI) */
#define LCD_CMD_CS_GPIO       39
#define LCD_CMD_SCK_GPIO      48
#define LCD_CMD_MOSI_GPIO     47

/* RGB Interface Pins */
#define LCD_DE_GPIO           18    // Data Enable
#define LCD_VSYNC_GPIO        17    // Vertical Sync
#define LCD_HSYNC_GPIO        16    // Horizontal Sync
#define LCD_PCLK_GPIO         21    // Pixel Clock

/* RGB Data Pins (16-bit RGB565) */
// Red (5 bits, R0-R4)
#define LCD_R0_GPIO           11
#define LCD_R1_GPIO           12
#define LCD_R2_GPIO           13
#define LCD_R3_GPIO           14
#define LCD_R4_GPIO           0

// Green (6 bits, G0-G5)
#define LCD_G0_GPIO           8
#define LCD_G1_GPIO           20
#define LCD_G2_GPIO           3
#define LCD_G3_GPIO           46
#define LCD_G4_GPIO           9
#define LCD_G5_GPIO           10

// Blue (5 bits, B0-B4)
#define LCD_B0_GPIO           4
#define LCD_B1_GPIO           5
#define LCD_B2_GPIO           6
#define LCD_B3_GPIO           7
#define LCD_B4_GPIO           15

/* Backlight */
#define LCD_BL_GPIO           38

/* LCD Timings */
#define LCD_PIXEL_CLOCK_HZ    (12 * 1000 * 1000)
#define LCD_HSYNC_FRONT_PORCH 10
#define LCD_HSYNC_PULSE_WIDTH 8
#define LCD_HSYNC_BACK_PORCH  50
#define LCD_VSYNC_FRONT_PORCH 10
#define LCD_VSYNC_PULSE_WIDTH 8
#define LCD_VSYNC_BACK_PORCH  20

/* ===============================================
   TOUCH CONFIGURATION - GT911
   =============================================== */
/* Note: IO45 is input-only on some ESP32-S3 variants.
 * Using safer alternative I2C pins for GT911:
 * - SDA: IO19 (safe bidirectional pin)
 * - SCL: IO20 is used by display, so trying IO45 (may need adjustment)
 * If IO45 doesn't work, consider IO2 or IO1 for SCL
 */
#define TOUCH_I2C_SDA_GPIO    19    // Safe bidirectional pin
#define TOUCH_I2C_SCL_GPIO    45    // Input-only, may need external pullup
#define TOUCH_I2C_INT_GPIO    -1    // Optional interrupt
#define TOUCH_I2C_RST_GPIO    -1    // Optional reset
#define TOUCH_I2C_ADDR        0x5D  // GT911 I2C address (or 0x14)
#define TOUCH_I2C_FREQ        400000

/* ===============================================
   MOTOR DRIVER - HR8833 I2C
   =============================================== */
#define MOTOR_I2C_SDA_GPIO    36
#define MOTOR_I2C_SCL_GPIO    37
#define MOTOR_I2C_ADDR        0x30
#define MOTOR_I2C_FREQ        400000

/* ===============================================
   TEMPERATURE SENSORS - DS18B20 OneWire
   =============================================== */
#define ONEWIRE_GPIO          35
#define TEMP_RESOLUTION       12    // 12-bit resolution
#define TEMP_SAMPLE_MS        750   // Time for 12-bit conversion

/* ===============================================
   PID CONTROL SETTINGS
   =============================================== */
#define TEC_MIN_POWER         -15000
#define TEC_MAX_POWER         15000
#define DEFAULT_SETPOINT      25.0f
#define DEFAULT_KP            100.0f
#define DEFAULT_KI            5.0f
#define DEFAULT_KD            20.0f
#define PID_SAMPLE_TIME_MS    1000

/* ===============================================
   SYSTEM SETTINGS
   =============================================== */
#define MAIN_TASK_STACK_SIZE  8192
#define MAIN_TASK_PRIORITY    5

#endif /* BOARD_CONFIG_H */
