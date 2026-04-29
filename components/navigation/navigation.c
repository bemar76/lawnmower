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
} nav_state_t;

#define FORWARD_BURST_STEPS  20

/* Render a 10-char battery bar: [####      ] 40% */
static void update_status_rows(void)
{
    uint32_t rpm = blade_get_rpm();
    int      pct = battery_get_percent();

    /* Row 2: blade RPM */
    lcd_printf(2, 0, "Blade: %4lu RPM", (unsigned long)rpm);

    /* Row 3: battery bar + percentage */
    if (pct < 0) {
        lcd_printf(3, 0, "Batt: --        ");
    } else {
        char bar[11];
        int  filled = pct / 10;   /* 0-10 blocks */
        for (int i = 0; i < 10; i++) bar[i] = (i < filled) ? '#' : ' ';
        bar[10] = '\0';
        lcd_printf(3, 0, "Batt:[%s]%3d%%", bar, pct);
    }
}

void navigation_task(void *arg)
{
    nav_state_t state = NAV_STATE_FORWARD;
    bool        forward_shown = false;
    ESP_LOGI(TAG, "Navigation task started");

    /* Abort stepper burst immediately if a bumper is triggered */
    stepper_set_abort_cb(bumper_any_pressed);

    while (1) {
        switch (state) {

        case NAV_STATE_FORWARD: {
            if (!forward_shown) {
                lcd_printf(0, 0, "Direction:      ");
                lcd_printf(1, 0, ">> FORWARD >>   ");
                blade_on();
                forward_shown = true;
            }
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
            update_status_rows();   /* refresh RPM + battery after each burst */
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
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
