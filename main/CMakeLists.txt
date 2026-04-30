cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES stepper hcsr04 bumper navigation lawnmower_config lcd blade battery webserver runtime_config
)
