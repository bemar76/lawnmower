cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "blade.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_gpio esp_driver_ledc esp_driver_pcnt esp_timer lawnmower_config
)
