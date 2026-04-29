#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t stepper_init(void);
void stepper_forward(uint32_t steps);
void stepper_backward(uint32_t steps);
void stepper_turn(int degrees);
void stepper_stop(void);

/* Set a callback that is polled every step.
 * If it returns true the current move is aborted immediately.
 * Pass NULL to disable. */
void stepper_set_abort_cb(bool (*cb)(void));

/* Set a callback invoked when an A4988 /FAULT pin goes active-low.
 * Called from the step-loop task context (not an ISR). Pass NULL to disable. */
void stepper_set_fault_cb(void (*cb)(void));
