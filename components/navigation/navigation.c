#include "navigation.h"
#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "navigation";

typedef enum {
    NAV_STATE_FORWARD,
    NAV_STATE_OBSTACLE_DETECTED,
    NAV_STATE_REVERSING,
    NAV_STATE_TURNING,
} nav_state_t;

#define FORWARD_BURST_STEPS  20

void navigation_task(void *arg)
{
    nav_state_t state = NAV_STATE_FORWARD;
    ESP_LOGI(TAG, "Navigation task started");

    /* Abort stepper burst immediately if a bumper is triggered */
    stepper_set_abort_cb(bumper_any_pressed);

    while (1) {
        switch (state) {

        case NAV_STATE_FORWARD: {
            int dist_cm = hcsr04_measure_cm();
            if (dist_cm >= 0 && dist_cm < CFG_OBSTACLE_DIST_CM) {
                ESP_LOGW(TAG, "Sonar obstacle at %d cm", dist_cm);
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            if (bumper_any_pressed()) {
                ESP_LOGW(TAG, "Bumper hit (mask=0x%02x)", bumper_read_mask());
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            stepper_forward(FORWARD_BURST_STEPS);
            break;
        }

        case NAV_STATE_OBSTACLE_DETECTED:
            ESP_LOGI(TAG, "Obstacle — reversing %lu steps", (unsigned long)CFG_REVERSE_STEPS);
            stepper_set_abort_cb(NULL);   /* disable during recovery — latch still set */
            bumper_clear_latch();
            state = NAV_STATE_REVERSING;
            break;

        case NAV_STATE_REVERSING:
            stepper_backward(CFG_REVERSE_STEPS);
            state = NAV_STATE_TURNING;
            break;

        case NAV_STATE_TURNING:
            ESP_LOGI(TAG, "Turning %d degrees", CFG_TURN_DEGREES);
            stepper_turn(CFG_TURN_DEGREES);
            bumper_clear_latch();                        /* clear any hits during turn */
            stepper_set_abort_cb(bumper_any_pressed);    /* re-enable for forward */
            state = NAV_STATE_FORWARD;
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
