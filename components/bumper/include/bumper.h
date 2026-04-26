#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t bumper_init(void);
bool bumper_any_pressed(void);
uint8_t bumper_read_mask(void);
