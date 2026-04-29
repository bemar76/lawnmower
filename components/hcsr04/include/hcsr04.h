#pragma once
#include "esp_err.h"
#include <stdint.h>

esp_err_t hcsr04_init(int trig_gpio, int echo_gpio);
int hcsr04_measure_cm(void);

/* Start a background task (Core 1) that continuously measures distance.
 * Call once after hcsr04_init(). Use hcsr04_get_last_cm() to read the result
 * without blocking. */
void hcsr04_start_task(void);

/* Returns the most recent distance in cm, or -1 if no echo received.
 * Safe to call from any task. */
int hcsr04_get_last_cm(void);
