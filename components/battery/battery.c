#include "battery.h"
#include "config.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "battery";

static adc_oneshot_unit_handle_t s_adc;

esp_err_t battery_init(void)
{
    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id  = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &s_adc));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten    = ADC_ATTEN_DB_12,       /* 0–3.3 V range */
        .bitwidth = ADC_BITWIDTH_DEFAULT,  /* 12-bit on ESP32 */
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, CFG_BATTERY_ADC_CHANNEL, &chan_cfg));

    ESP_LOGI(TAG, "Battery ADC channel %d ready", CFG_BATTERY_ADC_CHANNEL);
    return ESP_OK;
}

int battery_get_percent(void)
{
    int raw = 0;
    esp_err_t err = adc_oneshot_read(s_adc, CFG_BATTERY_ADC_CHANNEL, &raw);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "ADC read error: %s", esp_err_to_name(err));
        return -1;
    }
    /* 12-bit ADC: 0–4095 maps to 0–100 % */
    int pct = (raw * 100) / 4095;
    if (pct < 0)   pct = 0;
    if (pct > 100) pct = 100;
    return pct;
}
