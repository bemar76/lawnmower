cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "hcsr04.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_timer esp_driver_gpio
)
