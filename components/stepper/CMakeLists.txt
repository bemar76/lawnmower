cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "stepper.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_gpio lawnmower_config
)
