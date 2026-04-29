cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "battery.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_adc lawnmower_config
)
