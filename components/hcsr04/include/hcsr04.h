#pragma once
#include "esp_err.h"
#include <stdint.h>

esp_err_t hcsr04_init(int trig_gpio, int echo_gpio);
int hcsr04_measure_cm(void);
