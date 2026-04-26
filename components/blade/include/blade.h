#pragma once
#include "esp_err.h"
#include <stdbool.h>

esp_err_t blade_init(void);
void      blade_on(void);
void      blade_off(void);
bool      blade_is_on(void);
