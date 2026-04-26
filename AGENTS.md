# Lawnmower – Agent Instructions

DIY lawnmower controller built on an **ESP32** using **ESP-IDF v6** (native Espressif SDK) and **C**.

## Build & Flash

```sh
idf.py set-target esp32
idf.py build
idf.py flash monitor
```

Or use the **ESP-IDF VS Code extension** commands (Ctrl+Shift+P → ESP-IDF: ...).

## Project Structure

```
CMakeLists.txt          — top-level ESP-IDF project
main/
  main.c                — app_main: init components, start nav task
  config.h              — local copy of config (mirrors lawnmower_config component)
components/
  lawnmower_config/     — SHARED header-only component: all tunable parameters
    include/config.h    — THE single source of truth for pins, distances, speed
  stepper/              — NEMA stepper via A4988 driver (STEP/DIR/EN GPIO)
  hcsr04/               — HC-SR04 ultrasonic distance sensor
  bumper/               — 8 active-low bumper switches with pull-ups
  navigation/           — State-machine task: FORWARD → REVERSE → TURN → repeat
diagram.json            — Wokwi simulation wiring (ESP32 + A4988 + HC-SR04 + bumpers)
wokwi.toml              — Wokwi project config (points at build/*.elf)
```

## Key Conventions

- Language: **C** (C23 / gnu23), no C++
- SDK: **ESP-IDF v6** — use its component system, not Arduino libraries
- **All config in one place**: change pins, thresholds, speed in `components/lawnmower_config/include/config.h` — never hardcode elsewhere
- FreeRTOS tasks via `xTaskCreatePinnedToCore`; navigation on Core 0
- Logging: `ESP_LOGI/W/E` with tag = component name
- Error handling: always check `esp_err_t` with `ESP_ERROR_CHECK` or explicit handling
- ESP-IDF v6 API changes: use `esp_rom_delay_us()` (not `ets_delay_us`), `esp_driver_gpio` (not `driver`)
- `esp_log` and `freertos` are common requirements — do NOT list them in `REQUIRES`

## Hardware Context

- MCU: ESP32 (dual-core Xtensa LX6), 24 V battery
- Drive: 2× NEMA stepper via A4988 drivers; EN pin active-low; motors disabled between moves
- Sensing: HC-SR04 (blocking measurement, returns -1 on timeout) + 8 active-low bumper switches
- Safety: blade motor must default to OFF on any fault or watchdog reset

## Key Areas

| Area | Notes |
|------|-------|
| Config | `components/lawnmower_config/include/config.h` — only place to change tuning |
| Stepper | A4988 STEP/DIR/EN; tank-turn uses opposite wheel directions |
| HC-SR04 | `hcsr04_measure_cm()` blocks up to 25 ms; returns -1 on no echo |
| Bumper | `bumper_read_mask()` returns bitmask of pressed switches (active-low) |
| Navigation | State machine: FORWARD → detect → REVERSE `CFG_REVERSE_STEPS` → TURN `CFG_TURN_DEGREES` |
| Wokwi | `idf.py build` then open `diagram.json` with Wokwi extension → Start Simulation |
