#pragma once
#include <stdint.h>

/* Runtime-adjustable configuration. Initialised from compile-time defaults in
 * config.h. Values can be changed at runtime via the HTTP configuration page
 * without reflashing the firmware. */
typedef struct {
    int      obstacle_dist_cm;    /* stop/reverse if sonar reads closer than this */
    uint32_t reverse_steps;       /* steps to reverse after an obstacle */
    int      turn_degrees;        /* degrees to turn after reversing */
    uint32_t forward_timeout_ms;  /* stall declared if FORWARD runs longer than this */
    uint32_t blade_stall_ms;      /* blade stall window (hall-sensor mode) */
} runtime_config_t;

/* Returns a pointer to the single global instance. Thread-safe for 32-bit reads. */
runtime_config_t *rc_get(void);

/* Reset all values to compile-time defaults. */
void rc_reset_defaults(void);
