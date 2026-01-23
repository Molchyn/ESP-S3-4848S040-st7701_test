/**
 * Web Server for Remote Control and Monitoring
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize web server
 * @return ESP_OK on success
 */
esp_err_t web_server_init(void);

/**
 * @brief Start web server
 * @return ESP_OK on success
 */
esp_err_t web_server_start(void);

/**
 * @brief Stop web server
 */
void web_server_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* WEB_SERVER_H */
