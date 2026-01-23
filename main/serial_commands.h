/**
 * Serial Command Parser
 */

#ifndef SERIAL_COMMANDS_H
#define SERIAL_COMMANDS_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize serial command processor
 */
void serial_commands_init(void);

/**
 * @brief Process serial commands (call from main loop)
 */
void serial_commands_process(void);

#ifdef __cplusplus
}
#endif

#endif /* SERIAL_COMMANDS_H */
