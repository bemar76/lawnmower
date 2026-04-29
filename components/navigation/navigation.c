#include "navigation.h"
#include "stepper.h"
#include "hcsr04.h"
#include "bumper.h"
#include "blade.h"
#include "battery.h"
#include "lcd.h"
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
    NAV_STATE_STALL_RECOVERY,
} nav_state_t;

#define FORWARD_BURST_STEPS  100

/* Set by stepper fault-cb or blade stall-cb — both run in task context. */
static volatile bool s_stall_flag = false;

/* Combined abort callback: checked every step inside the stepper loops.
 * Returns true if the current move should stop immediately. */
static bool should_abort(void)
{
    if (bumper_any_pressed()) return true;
    int cm = hcsr04_get_last_cm();
    if (cm >= 0 && cm < CFG_OBSTACLE_DIST_CM) return true;
    return false;
}

/* Called from stepper step-loop (navigation task) or blade watchdog (timer task). */
static void on_stall(void)
{
    s_stall_flag = true;
}

/* Render row 2 (RPM) and row 3 (battery bar). */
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

/* Register all stall/fault callbacks. */
static void enable_stall_detection(void)
{
    stepper_set_fault_cb(on_stall);
    blade_set_stall_cb(on_stall);
}

/* Clear all stall/fault callbacks before recovery moves. */
static void disable_stall_detection(void)
{
    stepper_set_fault_cb(NULL);
    blade_set_stall_cb(NULL);
}

void navigation_task(void *arg)
{
    nav_state_t state        = NAV_STATE_FORWARD;
    bool        forward_shown = false;
    TickType_t  forward_start = 0;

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
                forward_shown = true;
            }
            /* ── Stall check (FAULT pin or blade hall watchdog) ── */
            if (s_stall_flag) {
                ESP_LOGE(TAG, "Stall flag set — entering stall recovery");
                state = NAV_STATE_STALL_RECOVERY;
                break;
            }
            /* ── Forward timeout ────────────────────────────────── */
            if ((xTaskGetTickCount() - forward_start) > pdMS_TO_TICKS(CFG_FORWARD_TIMEOUT_MS)) {
                ESP_LOGW(TAG, "Forward timeout (%d s) — possible stall",
                         CFG_FORWARD_TIMEOUT_MS / 1000);
                state = NAV_STATE_STALL_RECOVERY;
                break;
            }
            /* ── Normal obstacle detection ──────────────────────── */
            /* Sonar + bumper are checked via abort callback mid-burst.
             * After burst completes, re-check in case abort fired. */
            if (bumper_any_pressed()) {
                ESP_LOGW(TAG, "Bumper hit (mask=0x%02x)", bumper_read_mask());
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            int dist_cm = hcsr04_get_last_cm();
            if (dist_cm >= 0 && dist_cm < CFG_OBSTACLE_DIST_CM) {
                ESP_LOGW(TAG, "Sonar obstacle at %d cm", dist_cm);
                state = NAV_STATE_OBSTACLE_DETECTED;
                break;
            }
            stepper_forward(FORWARD_BURST_STEPS);
            update_status_rows();
            break;
        }

        case NAV_STATE_OBSTACLE_DETECTED:
            ESP_LOGI(TAG, "Obstacle — reversing %lu steps", (unsigned long)CFG_REVERSE_STEPS);
            blade_off();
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
            stepper_backward(CFG_REVERSE_STEPS);
            state = NAV_STATE_TURNING;
            break;

        case NAV_STATE_TURNING:
            ESP_LOGI(TAG, "Turning %d degrees", CFG_TURN_DEGREES);
            lcd_printf(0, 0, "Turning...      ");
            lcd_printf(1, 0, "%d deg          ", CFG_TURN_DEGREES);
            stepper_turn(CFG_TURN_DEGREES);
            bumper_clear_latch();
            stepper_set_abort_cb(bumper_any_pressed);
            state = NAV_STATE_FORWARD;
            break;

        case NAV_STATE_STALL_RECOVERY:
            blade_off();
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
            stepper_backward(CFG_REVERSE_STEPS);

            lcd_printf(0, 0, "Turning...      ");
            lcd_printf(1, 0, "%d deg          ", CFG_TURN_DEGREES);
            stepper_turn(CFG_TURN_DEGREES);

            bumper_clear_latch();
            stepper_set_abort_cb(should_abort);
            enable_stall_detection();
            state = NAV_STATE_FORWARD;
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
