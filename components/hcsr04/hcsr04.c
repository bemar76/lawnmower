#include "hcsr04.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "hcsr04";

#define ECHO_TIMEOUT_US  25000
/* HC-SR04 datasheet: min 60 ms between triggers. Task delay covers the rest. */
#define SONAR_TASK_DELAY_MS  50

static int              s_trig_gpio = -1;
static int              s_echo_gpio = -1;
static volatile int32_t s_last_cm   = -1;  /* updated by background task */

esp_err_t hcsr04_init(int trig_gpio, int echo_gpio)
{
    s_trig_gpio = trig_gpio;
    s_echo_gpio = echo_gpio;

    gpio_config_t trig_cfg = {
        .pin_bit_mask = (1ULL << trig_gpio),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&trig_cfg));
    gpio_set_level(trig_gpio, 0);

    gpio_config_t echo_cfg = {
        .pin_bit_mask = (1ULL << echo_gpio),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&echo_cfg));

    ESP_LOGI(TAG, "HC-SR04 initialised (TRIG=%d ECHO=%d)", trig_gpio, echo_gpio);
    return ESP_OK;
}

int hcsr04_measure_cm(void)
{
    gpio_set_level(s_trig_gpio, 0);
    esp_rom_delay_us(2);
    gpio_set_level(s_trig_gpio, 1);
    esp_rom_delay_us(10);
    gpio_set_level(s_trig_gpio, 0);

    int64_t start = esp_timer_get_time();
    while (gpio_get_level(s_echo_gpio) == 0) {
        if ((esp_timer_get_time() - start) > ECHO_TIMEOUT_US) {
            return -1;  /* no echo — no obstacle assumed */
        }
        taskYIELD();
    }

    int64_t echo_start = esp_timer_get_time();
    while (gpio_get_level(s_echo_gpio) == 1) {
        if ((esp_timer_get_time() - echo_start) > ECHO_TIMEOUT_US) {
            return -1;
        }
        taskYIELD();
    }

    int64_t echo_end = esp_timer_get_time();
    int distance_cm = (int)((echo_end - echo_start) * 0.0343f / 2.0f);
    return distance_cm;
}

static void hcsr04_task(void *arg)
{
    while (1) {
        s_last_cm = (int32_t)hcsr04_measure_cm();
        vTaskDelay(pdMS_TO_TICKS(SONAR_TASK_DELAY_MS));
    }
}

void hcsr04_start_task(void)
{
    xTaskCreatePinnedToCore(hcsr04_task, "sonar", 2048, NULL, 5, NULL, 1);
    ESP_LOGI(TAG, "Sonar background task started on Core 1");
}

int hcsr04_get_last_cm(void)
{
    return (int)s_last_cm;
}
