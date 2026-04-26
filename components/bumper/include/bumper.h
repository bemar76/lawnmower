#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t bumper_init(void);
bool      bumper_any_pressed(void);  /* true if GPIO low OR latch set */
uint8_t   bumper_read_mask(void);    /* live GPIO bitmask */
void      bumper_clear_latch(void);  /* call after handling a hit */
