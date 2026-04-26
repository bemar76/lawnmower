#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"

#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "navigation.h"
#include "config.h"

static const char *TAG = "main";

/* Brief LED self-test: green for 500 ms, red for 500 ms, then off.
 * Runs after stepper_init() has configured the LED GPIOs as outputs. */
static void led_selftest(void)
{
    ESP_LOGI(TAG, "LED self-test");
    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  1);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, 1);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   0);
    vTaskDelay(pdMS_TO_TICKS(500));

    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  0);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, 0);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    1);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   1);
    vTaskDelay(pdMS_TO_TICKS(500));

    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   0);
    ESP_LOGI(TAG, "LED self-test done");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Lawnmower starting up");

    ESP_ERROR_CHECK(stepper_init());
    led_selftest();

    ESP_ERROR_CHECK(hcsr04_init(CFG_SONAR_TRIG_GPIO, CFG_SONAR_ECHO_GPIO));
    ESP_ERROR_CHECK(bumper_init());

    xTaskCreatePinnedToCore(navigation_task, "nav", 4096, NULL, 5, NULL, 0);

    ESP_LOGI(TAG, "All tasks started");
}
