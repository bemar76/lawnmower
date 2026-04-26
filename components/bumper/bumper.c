#include "bumper.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_attr.h"

static const char *TAG = "bumper";

/* Interrupt latch: set by ISR on falling edge (active-low press).
 * Sticky until bumper_clear_latch() is called. */
static volatile uint8_t s_latch = 0;

static void IRAM_ATTR bumper_isr(void *arg)
{
    int idx = (int)(intptr_t)arg;
    s_latch |= (uint8_t)(1u << idx);
}

esp_err_t bumper_init(void)
{
    /* Install the shared GPIO ISR service once */
    esp_err_t ret = gpio_install_isr_service(0);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(ret);  /* real error */
    }

    for (int i = 0; i < CFG_BUMPER_COUNT; i++) {
        int gpio = CFG_BUMPER_GPIOS[i];
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << gpio),
            .mode         = GPIO_MODE_INPUT,
            .pull_up_en   = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type    = GPIO_INTR_NEGEDGE,  /* falling edge = press */
        };
        ESP_ERROR_CHECK(gpio_config(&cfg));
        ESP_ERROR_CHECK(gpio_isr_handler_add(gpio, bumper_isr, (void *)(intptr_t)i));
        ESP_LOGI(TAG, "Bumper %d on GPIO %d (interrupt)", i, gpio);
    }
    return ESP_OK;
}

void bumper_clear_latch(void)
{
    s_latch = 0;
}

bool bumper_any_pressed(void)
{
    if (s_latch) return true;
    return bumper_read_mask() != 0;
}

uint8_t bumper_read_mask(void)
{
    uint8_t mask = 0;
    for (int i = 0; i < CFG_BUMPER_COUNT; i++) {
        if (gpio_get_level(CFG_BUMPER_GPIOS[i]) == 0) {
            mask |= (1u << i);
        }
    }
    return mask;
}
