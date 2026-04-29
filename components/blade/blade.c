#include "blade.h"
#include "config.h"
#include "driver/ledc.h"
#include "esp_log.h"

#if CFG_BLADE_HALL_ENABLED
#include "driver/pulse_cnt.h"
#include "esp_timer.h"
#endif

static const char *TAG = "blade";

#define BLADE_SPEED_MODE   LEDC_LOW_SPEED_MODE
#define BLADE_TIMER        LEDC_TIMER_1
#define BLADE_CHANNEL      LEDC_CHANNEL_1
#define BLADE_RESOLUTION   LEDC_TIMER_10_BIT
#define BLADE_DUTY_MAX     ((1u << 10) - 1)   /* 1023 for 10-bit */

/* Watchdog fires every 250 ms; stall declared after N consecutive no-pulse windows. */
#define WATCHDOG_PERIOD_MS   250
#define STALL_WINDOWS        (CFG_BLADE_STALL_MS / WATCHDOG_PERIOD_MS)

static bool     s_on   = false;
static uint32_t s_duty = 0;

static void (*s_stall_cb)(void) = NULL;

void blade_set_stall_cb(void (*cb)(void))
{
    s_stall_cb = cb;
}

#if CFG_BLADE_HALL_ENABLED
static pcnt_unit_handle_t    s_pcnt_unit  = NULL;
static esp_timer_handle_t    s_watchdog   = NULL;
static int                   s_last_count = 0;
static int                   s_no_pulse_windows = 0;
static volatile uint32_t     s_rpm_display = 0;

static void watchdog_cb(void *arg)
{
    if (!s_on) {
        s_no_pulse_windows = 0;
        return;
    }
    int count = 0;
    pcnt_unit_get_count(s_pcnt_unit, &count);
    int delta = count - s_last_count;
    s_last_count = count;

    /* RPM = pulses/window  *  (60 000 ms/min / window_ms)  /  PPR */
    s_rpm_display = (uint32_t)((uint64_t)(delta > 0 ? delta : 0)
                               * 60000UL
                               / (WATCHDOG_PERIOD_MS * CFG_BLADE_HALL_PPR));
    if (s_rpm_display > CFG_BLADE_MAX_RPM) s_rpm_display = CFG_BLADE_MAX_RPM;

    if (delta <= 0) {
        s_no_pulse_windows++;
        if (s_no_pulse_windows >= STALL_WINDOWS) {
            s_no_pulse_windows = 0;
            ESP_LOGW(TAG, "Blade stall — no hall pulses for %d ms", CFG_BLADE_STALL_MS);
            if (s_stall_cb) s_stall_cb();
        }
    } else {
        s_no_pulse_windows = 0;
    }
}
#endif /* CFG_BLADE_HALL_ENABLED */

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

#if CFG_BLADE_HALL_ENABLED
    /* ── PCNT unit for hall-sensor pulse counting ─────────────────────── */
    pcnt_unit_config_t unit_cfg = {
        .low_limit  = -32768,
        .high_limit =  32767,
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_cfg, &s_pcnt_unit));

    pcnt_chan_config_t chan_cfg = {
        .edge_gpio_num  = CFG_BLADE_HALL_GPIO,
        .level_gpio_num = PCNT_PIN_NOT_USED,
    };
    pcnt_channel_handle_t chan = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(s_pcnt_unit, &chan_cfg, &chan));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(chan,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE,   /* rising  edge → +1 */
        PCNT_CHANNEL_EDGE_ACTION_HOLD));      /* falling edge → no change */
    ESP_ERROR_CHECK(pcnt_unit_enable(s_pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(s_pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(s_pcnt_unit));

    /* ── Watchdog timer ────────────────────────────────────────────────── */
    esp_timer_create_args_t timer_args = {
        .callback = watchdog_cb,
        .name     = "blade_wd",
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &s_watchdog));
    ESP_ERROR_CHECK(esp_timer_start_periodic(s_watchdog,
        (uint64_t)WATCHDOG_PERIOD_MS * 1000));   /* µs */
    ESP_LOGI(TAG, "Hall PCNT on GPIO %d, stall window %d ms",
             CFG_BLADE_HALL_GPIO, CFG_BLADE_STALL_MS);
#endif

    ESP_LOGI(TAG, "Blade PWM on GPIO %d, max RPM %lu",
             CFG_BLADE_PWM_GPIO, (unsigned long)CFG_BLADE_MAX_RPM);
    return ESP_OK;
}

void blade_on(void)
{
    if (!s_on) {
        s_duty = BLADE_DUTY_MAX;
        ledc_set_duty(BLADE_SPEED_MODE, BLADE_CHANNEL, s_duty);
        ledc_update_duty(BLADE_SPEED_MODE, BLADE_CHANNEL);
        s_on = true;
#if CFG_BLADE_HALL_ENABLED
        s_no_pulse_windows = 0;
        pcnt_unit_clear_count(s_pcnt_unit);
        s_last_count = 0;
#endif
        ESP_LOGI(TAG, "Blade ON (%lu RPM max)", (unsigned long)CFG_BLADE_MAX_RPM);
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
#if CFG_BLADE_HALL_ENABLED
    return s_rpm_display;
#else
    /* Simulation: RPM proportional to duty cycle. */
    return (uint32_t)((uint64_t)s_duty * CFG_BLADE_MAX_RPM / BLADE_DUTY_MAX);
#endif
}
