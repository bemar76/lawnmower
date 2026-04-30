cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "navigation.c"
    INCLUDE_DIRS "include"
    REQUIRES stepper hcsr04 bumper lawnmower_config lcd blade battery runtime_config
)
