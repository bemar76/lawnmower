#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"

#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "navigation.h"
#include "blade.h"
#include "battery.h"
#include "lcd.h"
#include "config.h"
#include "webserver.h"

static const char *TAG = "main";

/* Brief LED + LCD self-test */
static void led_selftest(void)
{
    ESP_LOGI(TAG, "LED self-test");
    lcd_printf(0, 0, "** LAWNMOWER **     ");
    lcd_printf(1, 0, "Self-test: LEDs     ");

    /* Green phase */
    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  1);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, 1);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   0);
    vTaskDelay(pdMS_TO_TICKS(500));

    /* Red phase */
    gpio_set_level(CFG_LEFT_LED_GREEN_GPIO,  0);
    gpio_set_level(CFG_RIGHT_LED_GREEN_GPIO, 0);
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    1);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   1);
    vTaskDelay(pdMS_TO_TICKS(500));

    /* All off */
    gpio_set_level(CFG_LEFT_LED_RED_GPIO,    0);
    gpio_set_level(CFG_RIGHT_LED_RED_GPIO,   0);

    lcd_printf(1, 0, "Self-test OK!       ");
    vTaskDelay(pdMS_TO_TICKS(500));
    ESP_LOGI(TAG, "LED self-test done");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Lawnmower starting up");

    ESP_ERROR_CHECK(lcd_init());
    lcd_printf(0, 0, "** LAWNMOWER **     ");
    lcd_printf(1, 0, "Starting...         ");

    ESP_ERROR_CHECK(stepper_init());
    led_selftest();

    ESP_ERROR_CHECK(hcsr04_init(CFG_SONAR_TRIG_GPIO, CFG_SONAR_ECHO_GPIO));
    hcsr04_start_task();
    ESP_ERROR_CHECK(bumper_init());
    ESP_ERROR_CHECK(blade_init());
    ESP_ERROR_CHECK(battery_init());

    ESP_ERROR_CHECK(webserver_start());

    lcd_printf(1, 0, "Ready!              ");
    vTaskDelay(pdMS_TO_TICKS(300));

    xTaskCreatePinnedToCore(navigation_task, "nav", 6144, NULL, 5, NULL, 0);

    ESP_LOGI(TAG, "All tasks started");
}
