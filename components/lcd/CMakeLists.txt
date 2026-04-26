cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "lcd.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_i2c lawnmower_config
)
