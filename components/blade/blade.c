#include "blade.h"
#include "config.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "blade";

#define BLADE_SPEED_MODE   LEDC_LOW_SPEED_MODE
#define BLADE_TIMER        LEDC_TIMER_1
#define BLADE_CHANNEL      LEDC_CHANNEL_1
#define BLADE_RESOLUTION   LEDC_TIMER_10_BIT
#define BLADE_DUTY_MAX     ((1u << 10) - 1)   /* 1023 for 10-bit */

static bool     s_on       = false;
static uint32_t s_duty     = 0;

esp_err_t blade_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode      = BLADE_SPEED_MODE,
        .duty_resolution = BLADE_RESOLUTION,
        .timer_num       = BLADE_TIMER,
        .freq_hz         = 1000,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t ch = {
        .gpio_num   = CFG_BLADE_PWM_GPIO,
        .speed_mode = BLADE_SPEED_MODE,
        .channel    = BLADE_CHANNEL,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = BLADE_TIMER,
        .duty       = 0,
        .hpoint     = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch));

    s_on   = false;
    s_duty = 0;
    ESP_LOGI(TAG, "Blade PWM on GPIO %d, max RPM %lu",
             CFG_BLADE_PWM_GPIO, (unsigned long)CFG_BLADE_MAX_RPM);
    return ESP_OK;
}

void blade_on(void)
{
    if (!s_on) {
        /* Clamp to max duty — motor never exceeds CFG_BLADE_MAX_RPM */
        s_duty = BLADE_DUTY_MAX;
        ledc_set_duty(BLADE_SPEED_MODE, BLADE_CHANNEL, s_duty);
        ledc_update_duty(BLADE_SPEED_MODE, BLADE_CHANNEL);
        s_on = true;
        ESP_LOGI(TAG, "Blade ON (%lu RPM)", (unsigned long)CFG_BLADE_MAX_RPM);
    }
}

void blade_off(void)
{
    if (s_on) {
        s_duty = 0;
        ledc_set_duty(BLADE_SPEED_MODE, BLADE_CHANNEL, 0);
        ledc_update_duty(BLADE_SPEED_MODE, BLADE_CHANNEL);
        s_on = false;
        ESP_LOGI(TAG, "Blade OFF");
    }
}

bool blade_is_on(void)
{
    return s_on;
}

uint32_t blade_get_rpm(void)
{
    /* Simulation: RPM proportional to duty cycle.
     * Real hardware: replace with PCNT hall-sensor pulse count over time window. */
    return (uint32_t)((uint64_t)s_duty * CFG_BLADE_MAX_RPM / BLADE_DUTY_MAX);
}
