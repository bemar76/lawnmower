#include "bumper.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "bumper";

esp_err_t bumper_init(void)
{
    for (int i = 0; i < CFG_BUMPER_COUNT; i++) {
        int gpio = CFG_BUMPER_GPIOS[i];
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << gpio),
            .mode         = GPIO_MODE_INPUT,
            .pull_up_en   = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type    = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&cfg));
        ESP_LOGI(TAG, "Bumper %d on GPIO %d", i, gpio);
    }
    return ESP_OK;
}

bool bumper_any_pressed(void)
{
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
