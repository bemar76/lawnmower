#include "navigation.h"
#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "blade.h"
#include "battery.h"
#include "lcd.h"
#include "config.h"
#include "runtime_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "navigation";

typedef enum {
    NAV_STATE_FORWARD,
    NAV_STATE_OBSTACLE_DETECTED,
    NAV_STATE_REVERSING,
    NAV_STATE_TURNING,
    NAV_STATE_STALL_RECOVERY,
} nav_state_t;

#define FORWARD_BURST_STEPS  100
#define LCD_UPDATE_EVERY     5

static volatile bool s_stall_flag = false;

static void on_stall(void)
{
    s_stall_flag = true;
}

static bool should_abort(void)
{
    if (bumper_any_pressed()) return true;
    int cm = hcsr04_get_last_cm();
    if (cm >= 0 && cm < rc_get()->obstacle_dist_cm) return true;
    return false;
}

static void update_status_rows(void)
{
    uint32_t rpm = blade_get_rpm();
    int      pct = battery_get_percent();
    lcd_printf(2, 0, "Blade: %4lu RPM", (unsigned long)rpm);
    if (pct < 0) {
        lcd_printf(3, 0, "Batt: --        ");
    } else {
        char bar[11];
        int  filled = pct / 10;
        for (int i = 0; i < 10; i++) bar[i] = (i < filled) ? '#' : ' ';
        bar[10] = '\0';
        lcd_printf(3, 0, "Batt:[%s]%3d%%", bar, pct);
    }
}

static void enable_stall_detection(void)
{
    stepper_set_fault_cb(on_stall);
    blade_set_stall_cb(on_stall);
}

static void disable_stall_detection(void)
{
    stepper_set_fault_cb(NULL);
    blade_set_stall_cb(NULL);
}

void navigation_task(void *arg)
{
    nav_state_t state         = NAV_STATE_FORWARD;
    bool        forward_shown = false;
    TickType_t  forward_start = 0;
    uint32_t    burst_count   = 0;

    ESP_LOGI(TAG, "Navigation task started");

    stepper_set_abort_cb(should_abort);
    enable_stall_detection();

    while (1) {
        switch (state) {

        case NAV_STATE_FORWARD: {
            if (!forward_shown) {
                lcd_printf(0, 0, "Direction:      ");
                lcd_printf(1, 0, ">> FORWARD >>   ");
                blade_on();
                forward_start = xTaskGetTickCount();
                burst_count   = 0;
                update_status_rows();
                forward_shown = true;
            }
            if (s_stall_flag) {
                ESP_LOGE(TAG, "Stall detected");
                stepper_stop();
                state = NAV_STATE_STALL_RECOVERY;
                break;
            }
            if ((xTaskGetTickCount() - forward_start) >
                    pdMS_TO_TICKS(rc_get()->forward_timeout_ms)) {
                ESP_LOGW(TAG, "Forward timeout (%lu ms)",
                         (unsigned long)rc_get()->forward_timeout_ms);
                stepper_stop();
                state = NAV_STATE_STALL_RECOVERY;
                break;
            }
            if (should_abort()) {
                stepper_stop();
                ESP_LOGW(TAG, "Obstacle pre-burst");
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            stepper_forward(FORWARD_BURST_STEPS);
            burst_count++;
            if (bumper_any_pressed() || should_abort()) {
                stepper_stop();
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            if (burst_count % LCD_UPDATE_EVERY == 0) {
                update_status_rows();
            }
            taskYIELD();
            break;
        }

        case NAV_STATE_OBSTACLE_DETECTED:
            ESP_LOGI(TAG, "Obstacle — reversing %lu steps",
                     (unsigned long)rc_get()->reverse_steps);
            blade_off();
            stepper_stop();
            lcd_printf(0, 0, "!! COLLISION !!");
            lcd_printf(1, 0, "Stopping...     ");
            update_status_rows();
            forward_shown = false;
            stepper_set_abort_cb(NULL);
            bumper_clear_latch();
            state = NAV_STATE_REVERSING;
            break;

        case NAV_STATE_REVERSING:
            lcd_printf(0, 0, "Reversing...    ");
            lcd_printf(1, 0, "<<< BACK <<<    ");
            stepper_backward(rc_get()->reverse_steps);
            state = NAV_STATE_TURNING;
            break;

        case NAV_STATE_TURNING:
            ESP_LOGI(TAG, "Turning %d degrees", rc_get()->turn_degrees);
            lcd_printf(0, 0, "Turning...      ");
            lcd_printf(1, 0, "%d deg          ", rc_get()->turn_degrees);
            stepper_turn(rc_get()->turn_degrees);
            bumper_clear_latch();
            stepper_set_abort_cb(should_abort);
            state = NAV_STATE_FORWARD;
            break;

        case NAV_STATE_STALL_RECOVERY:
            blade_off();
            stepper_stop();
            disable_stall_detection();
            stepper_set_abort_cb(NULL);
            bumper_clear_latch();
            s_stall_flag  = false;
            forward_shown = false;
            lcd_printf(0, 0, "!! STALL !!     ");
            lcd_printf(1, 0, "Motor blocked   ");
            update_status_rows();
            ESP_LOGE(TAG, "Stall recovery: reversing then turning");
            vTaskDelay(pdMS_TO_TICKS(2000));
            lcd_printf(0, 0, "Reversing...    ");
            lcd_printf(1, 0, "<<< BACK <<<    ");
            stepper_backward(rc_get()->reverse_steps);
            lcd_printf(0, 0, "Turning...      ");
            lcd_printf(1, 0, "%d deg          ", rc_get()->turn_degrees);
            stepper_turn(rc_get()->turn_degrees);
            bumper_clear_latch();
            stepper_set_abort_cb(should_abort);
            enable_stall_detection();
            state = NAV_STATE_FORWARD;
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
