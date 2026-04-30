cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "webserver.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_http_server esp_event esp_netif nvs_flash runtime_config lawnmower_config
)
