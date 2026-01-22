// Board definitions for ESP32-4848S040 with ST7701S RGB display
#ifndef BOARD_ESP32_4848S040_H
#define BOARD_ESP32_4848S040_H

// Memory settings
#define PSRAM_ENABLED 1
// #define PSRAM_SIZE (16 * 1024 * 1024)  // 16MB
// #define FLASH_SIZE (16 * 1024 * 1024)  // 16MB

// CPU settings
#define CPU_FREQUENCY 240  // MHz
#define FLASH_FREQUENCY 80  // MHz

// Feature flags
#define HAVE_DISPLAY 1
#define HAVE_TOUCH 1  // Set to 1 if using GT911 touchscreen
#define HAVE_SD_CARD 0  // SD card conflicts with display pins

#endif // BOARD_ESP32_4848S040_H
