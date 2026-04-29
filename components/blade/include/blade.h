#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t blade_init(void);
void      blade_on(void);
void      blade_off(void);
bool      blade_is_on(void);

/* Returns current blade speed in RPM.
 * In simulation: derived from PWM duty cycle.
 * On real hardware: replace with PCNT hall-sensor reading. */
uint32_t  blade_get_rpm(void);
