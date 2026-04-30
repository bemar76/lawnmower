#pragma once
#include "esp_err.h"

/* Start WiFi in AP mode and launch the HTTP configuration server.
 * Connect to SSID "Lawnmower" / password "mower1234", then open
 * http://192.168.4.1 to adjust runtime parameters.
 * Call once from app_main after nvs_flash_init / esp_netif_init. */
esp_err_t webserver_start(void);
