#include "blade.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG  = "blade";
static bool        s_on = false;

esp_err_t blade_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << CFG_BLADE_RELAY_GPIO),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    gpio_set_level(CFG_BLADE_RELAY_GPIO, 0);   /* relay off = blade stopped */
    s_on = false;
    ESP_LOGI(TAG, "Blade relay on GPIO %d, initially OFF", CFG_BLADE_RELAY_GPIO);
    return ESP_OK;
}

void blade_on(void)
{
    if (!s_on) {
        gpio_set_level(CFG_BLADE_RELAY_GPIO, 1);
        s_on = true;
        ESP_LOGI(TAG, "Blade ON");
    }
}

void blade_off(void)
{
    if (s_on) {
        gpio_set_level(CFG_BLADE_RELAY_GPIO, 0);
        s_on = false;
        ESP_LOGI(TAG, "Blade OFF");
    }
}

bool blade_is_on(void)
{
    return s_on;
}
