#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t blade_init(void);
void      blade_on(void);
void      blade_off(void);
bool      blade_is_on(void);

/* Returns current blade speed in RPM.
 * CFG_BLADE_HALL_ENABLED=1: measured via PCNT hall-sensor pulses.
 * CFG_BLADE_HALL_ENABLED=0: simulated from PWM duty cycle. */
uint32_t  blade_get_rpm(void);

/* Set callback invoked when a hall-sensor stall is detected (blade ON, no pulses
 * for CFG_BLADE_STALL_MS). Called from the esp_timer task. Pass NULL to disable.
 * Only active when CFG_BLADE_HALL_ENABLED=1. */
void blade_set_stall_cb(void (*cb)(void));
