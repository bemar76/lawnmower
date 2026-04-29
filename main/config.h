#pragma once
#include "esp_adc/adc_oneshot.h"  /* for ADC_CHANNEL_x types */

/* ── Motor pins ─────────────────────────────────────────────────────────── */
#define CFG_LEFT_STEP_GPIO      25
#define CFG_LEFT_DIR_GPIO       26
#define CFG_LEFT_EN_GPIO        27

#define CFG_RIGHT_STEP_GPIO     32
#define CFG_RIGHT_DIR_GPIO      33
#define CFG_RIGHT_EN_GPIO       14

/* ── HC-SR04 pins ────────────────────────────────────────────────────────── */
#define CFG_SONAR_TRIG_GPIO     5
#define CFG_SONAR_ECHO_GPIO     35   /* GPIO 35 is input-only — perfect for echo */

/* ── Bumper switch GPIOs (4 sides; 2 physical switches per side wired in parallel) ── */
/* Index: 0=left  1=front  2=right  3=back */
#define CFG_BUMPER_COUNT        4
static const int CFG_BUMPER_GPIOS[CFG_BUMPER_COUNT] = {13, 12, 4, 2};
#define CFG_BUMPER_LEFT   0
#define CFG_BUMPER_FRONT  1
#define CFG_BUMPER_RIGHT  2
#define CFG_BUMPER_BACK   3

/* ── Obstacle avoidance ──────────────────────────────────────────────────── */
#define CFG_OBSTACLE_DIST_CM    20
#define CFG_REVERSE_STEPS       400
#define CFG_TURN_DEGREES        120

/* ── Stepper motor ───────────────────────────────────────────────────────── */
#define CFG_STEPS_PER_REV           200
#define CFG_WHEEL_DIAMETER_MM       100
#define CFG_WHEEL_CIRCUMFERENCE_MM  314
#define CFG_WHEELBASE_MM            300
#define CFG_MAX_SPEED_MM_S          278
#define CFG_STEP_DELAY_US \
    (1000000UL * CFG_WHEEL_CIRCUMFERENCE_MM / (CFG_STEPS_PER_REV * CFG_MAX_SPEED_MM_S))

/* ── Direction indicator LEDs ────────────────────────────────────────────── */
#define CFG_LEFT_LED_GREEN_GPIO   21
#define CFG_LEFT_LED_RED_GPIO     22
#define CFG_RIGHT_LED_GREEN_GPIO  23
#define CFG_RIGHT_LED_RED_GPIO    18

/* ── LCD display (20×4, I2C via PCF8574 backpack) ─────────────────────────────────────────────────────────── */
#define CFG_LCD_SDA_GPIO    16
#define CFG_LCD_SCL_GPIO    17
#define CFG_LCD_I2C_ADDR    0x27

/* ── Blade motor (BLDC via ESC, PWM-controlled) ───────────────────────────────────── */
#define CFG_BLADE_PWM_GPIO   19
#define CFG_BLADE_MAX_RPM    3000UL

/* ── Battery ADC ────────────────────────────────────────────────────────────────── */
#define CFG_BATTERY_ADC_CHANNEL  ADC_CHANNEL_0   /* GPIO 36 / VP */
