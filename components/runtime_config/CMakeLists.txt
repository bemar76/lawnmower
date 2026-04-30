cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "runtime_config.c"
    INCLUDE_DIRS "include"
    REQUIRES lawnmower_config
)
