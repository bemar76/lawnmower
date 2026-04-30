#include "stepper.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include <math.h>

static const char *TAG = "stepper";

static bool (*s_abort_cb)(void) = NULL;
static void (*s_fault_cb)(void) = NULL;

void stepper_set_abort_cb(bool (*cb)(void))
{
    s_abort_cb = cb;
}

void stepper_set_fault_cb(void (*cb)(void))
{
    s_fault_cb = cb;
}
static void configure_output(int gpio)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << gpio),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

/* GPIO34/39 are input-only on real ESP32 (no internal pull-up).
 * External 10 kΩ pull-up to 3V3 is required on real hardware.
 * In Wokwi, gpio_config() accepts PULLUP_ENABLE for these pins even though
 * real hardware ignores it — so the simulation reads HIGH when unpressed. */
#if CFG_STEPPER_FAULT_ENABLED
static void configure_fault_input(int gpio)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << gpio),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
}
#endif

static bool check_fault(void)
{
#if CFG_STEPPER_FAULT_ENABLED
    if (gpio_get_level(CFG_STEPPER_FAULT_L_GPIO) == 0 ||
        gpio_get_level(CFG_STEPPER_FAULT_R_GPIO) == 0) {
        ESP_LOGE(TAG, "Motor /FAULT active — aborting move");
        gpio_set_level(CFG_LEFT_EN_GPIO,  1);
        gpio_set_level(CFG_RIGHT_EN_GPIO, 1);
        if (s_fault_cb) s_fault_cb();
        return true;
    }
#endif
    return false;
}

static void step_once(int step_gpio)
{
    gpio_set_level(step_gpio, 1);
    esp_rom_delay_us(CFG_STEP_DELAY_US / 2);
    gpio_set_level(step_gpio, 0);
    esp_rom_delay_us(CFG_STEP_DELAY_US / 2);
}

static uint32_t degrees_to_steps(int degrees)
{
    double arc_mm = (fabs((double)degrees) / 360.0)
                    * M_PI * (double)CFG_WHEELBASE_MM;
    double steps  = arc_mm / (double)CFG_WHEEL_CIRCUMFERENCE_MM
                    * (double)CFG_STEPS_PER_REV;
    return (uint32_t)(steps + 0.5);
}

/* Set direction LEDs: green when forward, red when backward */
static void set_direction_leds(bool left_fwd, bool right_fwd)
{
    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  left_fwd  ? 1 : 0);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    left_fwd  ? 0 : 1);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, right_fwd ? 1 : 0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   right_fwd ? 0 : 1);
}

esp_err_t stepper_init(void)
{
    ESP_LOGI(TAG, "Initialising stepper GPIOs");
    configure_output(CFG_LEFT_STEP_GPIO);
    configure_output(CFG_LEFT_DIR_GPIO);
    configure_output(CFG_LEFT_EN_GPIO);
    configure_output(CFG_RIGHT_STEP_GPIO);
    configure_output(CFG_RIGHT_DIR_GPIO);
    configure_output(CFG_RIGHT_EN_GPIO);
    gpio_set_level(CFG_LEFT_EN_GPIO,  1);
    gpio_set_level(CFG_RIGHT_EN_GPIO, 1);

    /* Direction indicator LEDs */
    configure_output(CFG_LEFT_LED_GREEN_GPIO);
    configure_output(CFG_LEFT_LED_RED_GPIO);
    configure_output(CFG_RIGHT_LED_GREEN_GPIO);
    configure_output(CFG_RIGHT_LED_RED_GPIO);
    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  0);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    0);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, 0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   0);

    /* A4988 /FAULT inputs (active-low, open-drain; external pull-up required) */
#if CFG_STEPPER_FAULT_ENABLED
    configure_fault_input(CFG_STEPPER_FAULT_L_GPIO);
    configure_fault_input(CFG_STEPPER_FAULT_R_GPIO);
#endif

    return ESP_OK;
}

void stepper_forward(uint32_t steps)
{
    gpio_set_level(CFG_LEFT_DIR_GPIO,  0);
    gpio_set_level(CFG_RIGHT_DIR_GPIO, 1);   /* mirrored mount */
    set_direction_leds(true, true);
    gpio_set_level(CFG_LEFT_EN_GPIO,   0);
    gpio_set_level(CFG_RIGHT_EN_GPIO,  0);
    for (uint32_t i = 0; i < steps; i++) {
        if (s_abort_cb && s_abort_cb()) break;
        if (check_fault()) break;
        step_once(CFG_LEFT_STEP_GPIO);
        step_once(CFG_RIGHT_STEP_GPIO);
    }
    /* EN stays LOW — motors remain energised for the next burst.
     * Navigation calls stepper_stop() explicitly on state change. */
}

void stepper_backward(uint32_t steps)
{
    gpio_set_level(CFG_LEFT_DIR_GPIO,  1);
    gpio_set_level(CFG_RIGHT_DIR_GPIO, 0);
    set_direction_leds(false, false);
    gpio_set_level(CFG_LEFT_EN_GPIO,   0);
    gpio_set_level(CFG_RIGHT_EN_GPIO,  0);
    for (uint32_t i = 0; i < steps; i++) {
        if (s_abort_cb && s_abort_cb()) break;
        if (check_fault()) break;
        step_once(CFG_LEFT_STEP_GPIO);
        step_once(CFG_RIGHT_STEP_GPIO);
    }
    stepper_stop();
}

void stepper_turn(int degrees)
{
    if (degrees == 0) return;
    uint32_t steps = degrees_to_steps(degrees);
    if (degrees > 0) {
        gpio_set_level(CFG_LEFT_DIR_GPIO,  0);
        gpio_set_level(CFG_RIGHT_DIR_GPIO, 0);
    } else {
        gpio_set_level(CFG_LEFT_DIR_GPIO,  1);
        gpio_set_level(CFG_RIGHT_DIR_GPIO, 1);
    }
    set_direction_leds(degrees > 0, degrees < 0);
    gpio_set_level(CFG_LEFT_EN_GPIO,  0);
    gpio_set_level(CFG_RIGHT_EN_GPIO, 0);
    for (uint32_t i = 0; i < steps; i++) {
        if (s_abort_cb && s_abort_cb()) break;
        if (check_fault()) break;
        step_once(CFG_LEFT_STEP_GPIO);
        step_once(CFG_RIGHT_STEP_GPIO);
    }
    stepper_stop();
}

void stepper_stop(void)
{
    gpio_set_level(CFG_LEFT_EN_GPIO,  1);
    gpio_set_level(CFG_RIGHT_EN_GPIO, 1);
    /* LEDs intentionally left as-is: they show the last direction */
}
