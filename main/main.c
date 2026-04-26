#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"

#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "navigation.h"
#include "config.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "Lawnmower starting up");

    ESP_ERROR_CHECK(stepper_init());
    ESP_ERROR_CHECK(hcsr04_init(CFG_SONAR_TRIG_GPIO, CFG_SONAR_ECHO_GPIO));
    ESP_ERROR_CHECK(bumper_init());

    xTaskCreatePinnedToCore(navigation_task, "nav", 4096, NULL, 5, NULL, 0);

    ESP_LOGI(TAG, "All tasks started");
}
