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
/* Distance threshold in cm — stop and reverse if closer than this */
#define CFG_OBSTACLE_DIST_CM    20

/* Distance to reverse after hitting obstacle (in stepper steps) */
#define CFG_REVERSE_STEPS       400

/* Degrees to turn after reversing (0–360) */
#define CFG_TURN_DEGREES        120

/* ── Stepper motor ───────────────────────────────────────────────────────── */
/* Steps per revolution for the stepper driver micro-step setting */
#define CFG_STEPS_PER_REV           200

/* Wheel diameter in mm (physical measurement) */
#define CFG_WHEEL_DIAMETER_MM       100

/* Wheel circumference in mm — measure the real wheel for accuracy.
 * Approximation: diameter_mm * 314 / 100  (π ≈ 3.14) */
#define CFG_WHEEL_CIRCUMFERENCE_MM  314

/* Wheel base in mm (distance between left and right wheels) */
#define CFG_WHEELBASE_MM            300

/* Maximum forward/backward speed in mm/s.
 * 1 km/h = 278 mm/s   |   0.5 km/h = 139 mm/s */
#define CFG_MAX_SPEED_MM_S          278

/* Step delay derived from speed — do not edit directly, change CFG_MAX_SPEED_MM_S.
 * delay_us = 1 000 000 * circumference / (steps_per_rev * speed_mm_s) */
#define CFG_STEP_DELAY_US \
    (1000000UL * CFG_WHEEL_CIRCUMFERENCE_MM / (CFG_STEPS_PER_REV * CFG_MAX_SPEED_MM_S))

/* ── Direction indicator LEDs ────────────────────────────────────────────── */
/* Left motor: green = forward, red = backward */
#define CFG_LEFT_LED_GREEN_GPIO   21
#define CFG_LEFT_LED_RED_GPIO     22
/* Right motor: green = forward, red = backward */
#define CFG_RIGHT_LED_GREEN_GPIO  23
#define CFG_RIGHT_LED_RED_GPIO    18

/* ── LCD display (20×4, I2C via PCF8574 backpack) ─────────────────────────────────────────────────────────── */
#define CFG_LCD_SDA_GPIO    16
#define CFG_LCD_SCL_GPIO    17
#define CFG_LCD_I2C_ADDR    0x27

/* ── Blade motor (BLDC via ESC, PWM-controlled) ───────────────────────────────────── */
/* PWM signal to ESC; motor power comes from battery via ESC, never from ESP. */
#define CFG_BLADE_PWM_GPIO   19
/* Maximum blade speed in RPM — the motor will never exceed this.              */
#define CFG_BLADE_MAX_RPM    3000UL

/* ── Battery ADC ────────────────────────────────────────────────────────────────── */
/* GPIO 36 (VP) = ADC1 channel 0 — connect voltage divider or potentiometer.  */
#define CFG_BATTERY_ADC_CHANNEL  ADC_CHANNEL_0   /* GPIO 36 / VP */

/* ── Stepper FAULT detection (A4988 /FAULT pin, active-low, open-drain) ─────────── */
/* GPIO34/39 have NO internal pull-ups (input-only pins) — do not use for /FAULT.    */
/* GPIO15 and GPIO0 have internal pull-ups and are otherwise free on this board.     */
/* On real hardware: GPIO0 has an on-board 10 kΩ pull-up to 3V3 on DevKit modules.  */
#define CFG_STEPPER_FAULT_ENABLED 1   /* 1 = enabled, 0 = disable for testing */
#define CFG_STEPPER_FAULT_L_GPIO  15   /* Left  A4988 /FAULT */
#define CFG_STEPPER_FAULT_R_GPIO   3   /* Right A4988 /FAULT (GPIO3 / RX0) */

/* ── Blade Hall-sensor (PCNT pulse counting) ─────────────────────────────────────── */
/* Set to 1 on real hardware. Keep 0 for Wokwi (no automatic pulse source available). */
#define CFG_BLADE_HALL_ENABLED    0
#define CFG_BLADE_HALL_GPIO       15   /* Hall pulse input GPIO — share with FAULT_L if HALL disabled */
#define CFG_BLADE_HALL_PPR        6    /* Pulses per revolution (3-phase BLDC = 6 edges) */

/* ── Stall detection thresholds ──────────────────────────────────────────────────── */
/* Blade: declare stall if ON but no hall pulses received within this window (ms).    */
#define CFG_BLADE_STALL_MS        500
/* Navigation: declare stall if FORWARD runs longer than this without an incident (ms). */
#define CFG_FORWARD_TIMEOUT_MS    30000
