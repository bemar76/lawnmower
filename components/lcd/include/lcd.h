#pragma once
#include "esp_err.h"
#include <stdint.h>

esp_err_t lcd_init(void);
void      lcd_clear(void);
void      lcd_set_cursor(uint8_t row, uint8_t col);
void      lcd_print(const char *str);
void      lcd_printf(uint8_t row, uint8_t col, const char *fmt, ...);
