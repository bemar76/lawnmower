#pragma once
#include "esp_err.h"
#include <stdint.h>

esp_err_t battery_init(void);

/* Returns battery charge as 0–100 %.
 * Simulation: potentiometer on CFG_BATTERY_ADC_GPIO (0V=0%, 3.3V=100%). */
int battery_get_percent(void);
