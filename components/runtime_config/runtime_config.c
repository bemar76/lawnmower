#include "runtime_config.h"
#include "config.h"

static runtime_config_t s_cfg = {
    .obstacle_dist_cm  = CFG_OBSTACLE_DIST_CM,
    .reverse_steps     = CFG_REVERSE_STEPS,
    .turn_degrees      = CFG_TURN_DEGREES,
    .forward_timeout_ms = CFG_FORWARD_TIMEOUT_MS,
    .blade_stall_ms    = CFG_BLADE_STALL_MS,
};

runtime_config_t *rc_get(void)
{
    return &s_cfg;
}

void rc_reset_defaults(void)
{
    s_cfg.obstacle_dist_cm   = CFG_OBSTACLE_DIST_CM;
    s_cfg.reverse_steps      = CFG_REVERSE_STEPS;
    s_cfg.turn_degrees       = CFG_TURN_DEGREES;
    s_cfg.forward_timeout_ms = CFG_FORWARD_TIMEOUT_MS;
    s_cfg.blade_stall_ms     = CFG_BLADE_STALL_MS;
}
