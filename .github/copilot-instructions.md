# Copilot instructions for Servo Tester

## Project overview

This repository is a PlatformIO firmware project for an Arduino Pro Mini ATmega328P-based RC servo tester. The firmware drives a servo output, reads button input, renders to an SSD1306 OLED, and monitors servo rail current/voltage with an INA3221 sensor board.

The repo is hardware-focused and is intentionally built around a single embedded firmware loop rather than a general-purpose app architecture.

## Build, test, and validation commands

Use PlatformIO from the repository root.

- Build firmware:
  - `platformio run -e pro16MHzatmega328`
  - If `platformio` is not on PATH, use:
    - `& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e pro16MHzatmega328`
- Upload firmware to the board:
  - `platformio run -e pro16MHzatmega328 -t upload`
  - Or with the explicit executable path above.
- Run a single PlatformIO test when test files are added under `test/`:
  - `platformio test -e pro16MHzatmega328 --filter <test_name>`
  - Example pattern: `platformio test -e pro16MHzatmega328 --filter settings_store`
- Current repo state: there is no checked-in unit test suite under `test/`, so `platformio test -e pro16MHzatmega328` currently fails with "Nothing to build" until test files are added.
- There is no dedicated lint target or linter configuration in this repo. The project-level validation target is the PlatformIO build.

## High-level architecture

Important runtime flow:

- `src/main.cpp` creates a single `AppController` instance and calls `begin()` once, then `update()` in the main loop.
- `src/app_controller.*` is the central state machine for the firmware. It manages control modes (`POT`, `CENTER`, `SWEEP`), settings screens, servo output timing, UI transitions, and hardware coordination.
- `src/button_input.*` owns debouncing and button edge detection. It feeds the controller with short/long press events instead of letting the controller read raw GPIO directly.
- `src/display_ui.*` renders the OLED screens and settings UI; it should stay presentation-focused.
- `src/ina_monitor.*` handles INA3221 communication, current/voltage readings, peak tracking, and alert thresholds.
- `src/settings_store.*` loads/saves runtime settings from EEPROM and validates values before they are applied.
- `src/app_types.h` contains the shared enums and settings data structures used by the controller and other modules.
- `include/config.h` is the main compile-time source of truth for hardware pin assignments, PWM ranges, timing constants, ADC scaling, alert thresholds, and UI refresh behavior.
- `include/lang.h` plus `SERVO_TESTER_LANGUAGE` select the compiled UI language. Flash space is a real constraint on AVR; language selection is intentionally compile-time, not runtime.

The repo also contains hardware design collateral:

- `hardware/Kicad/Servo Tester/` contains the KiCad PCB and schematic source.
- `hardware/Schematics/` contains exported schema PDFs.
- `pins.txt` is the current pin map reference and should align with `include/config.h`.

## Key repository conventions

- Treat `include/config.h` and `pins.txt` as the hardware truth for pin map and calibration settings. If you change one, check the other and the relevant documentation.
- Keep the firmware event loop non-blocking. This project is designed around repeated `update()` cycles rather than long blocking waits or `delay()`-heavy control flow.
- Keep UI rendering and hardware reads in their modules. `display_ui.*` should render state; `ina_monitor.*` should read sensors; `settings_store.*` should persist settings. Do not mix unrelated concerns in the controller.
- Settings are stored in EEPROM and are versioned with `Config::SETTINGS_VERSION`. If the `Settings` layout changes, update the storage version and migration logic together.
- The default compile target is the 16 MHz 5V Pro Mini variant in `platformio.ini` (`pro16MHzatmega328`). Keep changes compatible with that hardware unless the project intentionally targets a new board profile.
- This project is still WIP; behavior and hardware assumptions may change across commits. Prefer small, local changes that fit the existing architecture rather than broad rewrites.
- Because the project is AVR/embedded firmware, avoid assumptions from desktop app or web-app conventions. Use tight memory-aware, low-level patterns that respect the 2 KB RAM and 30 KB flash limits.

## Useful project references

- `README.md` for feature overview and configuration notes
- `MANUAL.md` for controls, screens, and user-facing behavior
- `platformio.ini` for the PlatformIO environment and library dependencies
- `include/config.h` for compile-time configuration and hardware constants
- `pins.txt` for pin mapping
- `hardware/README.md` for hardware-side project context

## Current repo status

- No dedicated AI instructions, AGENTS.md, or repo-specific conventions file existed before this addition.
- The project is a single-board embedded firmware repo with a PlatformIO build as the main validation path.
