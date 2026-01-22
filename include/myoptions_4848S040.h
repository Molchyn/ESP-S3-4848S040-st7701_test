// ===============================================
// CONFIGURATION FOR ESP32-4848S040 WITH ST7701S + DS18B20 + HR8833
// ===============================================
// Combined project with:
// - ST7701 RGB 480x480 4.0" Display
// - 2x DS18B20 Temperature Sensors (OneWire)
// - Wemos HR8833 I2C Motor Driver
// - PID Temperature Control

#ifndef myoptions_4848S040_h
#define myoptions_4848S040_h

/* ===============================================
   DISPLAY CONFIGURATION
   =============================================== */
#define DISPLAY_WIDTH         480
#define DISPLAY_HEIGHT        480
#define BACKLIGHT_FREQ        5000    // Backlight PWM frequency (Hz)

/* ===============================================
   DISPLAY PINS - ST7701S RGB Panel
   =============================================== */
// ST7701S command bus (SWSPI)
#define ST7701_CS             39      // Chip Select
#define ST7701_SCK            48      // Serial Clock
#define ST7701_SDA            47      // Serial Data (MOSI)

// RGB sync signals
#define ST7701_DE             18      // Data Enable
#define ST7701_VSYNC          17      // Vertical Sync
#define ST7701_HSYNC          16      // Horizontal Sync
#define ST7701_PCLK           21      // Pixel Clock

// RGB Data Pins (16-bit interface, RGB565 format)
// Red data pins R0..R4 (LSB→MSB) - bits 11-15
#define ST7701_D11            11      // R0 (Red bit 0)
#define ST7701_D12            12      // R1 (Red bit 1)
#define ST7701_D13            13      // R2 (Red bit 2)
#define ST7701_D14            14      // R3 (Red bit 3)
#define ST7701_D15            0       // R4 (Red bit 4)

// Green data pins G0..G5 - bits 5-10
#define ST7701_D5             8       // G0 (Green bit 0)
#define ST7701_D6             20      // G1 (Green bit 1)
#define ST7701_D7             3       // G2 (Green bit 2)
#define ST7701_D8             46      // G3 (Green bit 3)
#define ST7701_D9             9       // G4 (Green bit 4)
#define ST7701_D10            10      // G5 (Green bit 5)

// Blue data pins B0..B4 (LSB→MSB) - bits 0-4
#define ST7701_D0             4       // B0 (Blue bit 0)
#define ST7701_D1             5       // B1 (Blue bit 1)
#define ST7701_D2             6       // B2 (Blue bit 2)
#define ST7701_D3             7       // B3 (Blue bit 3)
#define ST7701_D4             15      // B4 (Blue bit 4)

// Backlight control
#define ST7701_BL             38      // Backlight pin (PWM capable)

/* ===============================================
   I2C (Sensors, Motor Driver, Touchscreen)
   =============================================== */
#define I2C_SDA               19           // I2C SDA
#define I2C_SCL               45           // I2C SCL
#define I2C_SPEED             400000       // I2C speed (400 kHz standard)

// Motor driver I2C address
#define MOTOR_I2C_ADDRESS     0x30         // Default HR8833 I2C address

/* ===============================================
   TEMPERATURE SENSORS (DS18B20 - OneWire)
   =============================================== */
#define ONE_WIRE_BUS          37           // OneWire data pin
#define TEMP_SAMPLE_INTERVAL  750          // Temperature read interval (ms)

/* ===============================================
   TEC/MOTOR CONTROL (Thermoelectric/Motor Power)
   =============================================== */
#define TEC_MIN_POWER         -15000       // Motor minimum power (reverse)
#define TEC_MAX_POWER         15000        // Motor maximum power (forward)
#define TEC_DEFAULT_POWER     0            // Motor default power (off)

/* ===============================================
   PID CONTROL DEFAULTS
   =============================================== */
#define DEFAULT_SETPOINT      25.0         // Default target temperature (°C)
#define DEFAULT_KP            100.0        // Default proportional gain
#define DEFAULT_KI            5.0          // Default integral gain
#define DEFAULT_KD            20.0         // Default derivative gain
#define PID_SAMPLE_TIME       1000         // PID sample time (ms)

/* ===============================================
   SYSTEM SETTINGS
   =============================================== */
#define CORE_DEBUG_LEVEL      0            // Debug level (0=off, 5=verbose)
#define WDT_TIMEOUT           30           // Watchdog timeout (seconds)

/* ===============================================
   FEATURE FLAGS
   =============================================== */
#define ENABLE_BRIGHTNESS_CONTROL          // Enable backlight brightness control
#define ENABLE_DISPLAY_INFO                // Show system info on display
#define ENABLE_SERIAL_MONITOR              // Enable serial output

#endif // myoptions_4848S040_h
