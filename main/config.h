#pragma once

/* ── Motor pins ─────────────────────────────────────────────────────────── */
#define CFG_LEFT_STEP_GPIO      25
#define CFG_LEFT_DIR_GPIO       26
#define CFG_LEFT_EN_GPIO        27

#define CFG_RIGHT_STEP_GPIO     32
#define CFG_RIGHT_DIR_GPIO      33
#define CFG_RIGHT_EN_GPIO       14

/* ── HC-SR04 pins ────────────────────────────────────────────────────────── */
#define CFG_SONAR_TRIG_GPIO     5
#define CFG_SONAR_ECHO_GPIO     18

/* ── Bumper switch GPIOs (8 switches, active-low with pull-up) ───────────── */
#define CFG_BUMPER_COUNT        8
static const int CFG_BUMPER_GPIOS[CFG_BUMPER_COUNT] = {13, 12, 4, 2, 15, 16, 17, 19};

/* ── Obstacle avoidance ──────────────────────────────────────────────────── */
/* Distance threshold in cm — stop and reverse if closer than this */
#define CFG_OBSTACLE_DIST_CM    20

/* Distance to reverse after hitting obstacle (in stepper steps) */
#define CFG_REVERSE_STEPS       400

/* Degrees to turn after reversing (0–360) */
#define CFG_TURN_DEGREES        120

/* ── Stepper motor ───────────────────────────────────────────────────────── */
/* Steps per revolution for the stepper driver micro-step setting */
#define CFG_STEPS_PER_REV       200

/* Delay between steps in microseconds (controls speed) */
#define CFG_STEP_DELAY_US       800

/* Wheel base in mm (distance between left and right wheels) */
#define CFG_WHEELBASE_MM        300

/* Wheel circumference in mm */
#define CFG_WHEEL_CIRCUMFERENCE_MM  200
