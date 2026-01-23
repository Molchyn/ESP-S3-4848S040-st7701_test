/**
 * UI Manager for LVGL-based Interface
 */

#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize UI
 */
void ui_init(void);

/**
 * @brief Update UI with latest data
 */
void ui_update(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_MANAGER_H */
