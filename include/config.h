#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Compile-time UI language selection. Only the selected language is compiled in.
#define SERVO_TESTER_LANG_EN 0
#define SERVO_TESTER_LANG_CZ 1
#define SERVO_TESTER_LANGUAGE SERVO_TESTER_LANG_EN

namespace Config
{
// Centralized compile-time configuration.
// Keep hardware pinout and behavior constants here.

// SSD1306 OLED parameters (software SPI wiring)
constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_MOSI = 10;   // Display DIN / D1
constexpr uint8_t OLED_CLK = 9;   // Display CLK / D0
constexpr uint8_t OLED_DC = 12;    // Display D/C
constexpr uint8_t OLED_CS = 13;    // Display CS
constexpr uint8_t OLED_RESET = 11; // Display RST

// Device I/O pins
constexpr uint8_t SERVO_PIN = 6;
constexpr uint8_t POT_PIN = A0;
// Potentiometer filtering for the servo output (POT mode).
constexpr uint8_t POT_OVERSAMPLE = 4;   // ADC reads averaged per loop (sum range 0..1023*N).
constexpr uint8_t POT_FILTER_SHIFT = 2; // IIR smoothing weight 1/2^shift per loop (0 = off).
constexpr uint16_t POT_HYSTERESIS = 8;  // Ignore changes up to this many oversampled LSB (8/4 = 2 ADC LSB).
// Servo rail voltage sensing (ADC)
constexpr uint8_t SERVO_VSENSE_PIN = A1;
constexpr float SERVO_VSENSE_R1_OHMS = 47000.0f; // top resistor to V+
constexpr float SERVO_VSENSE_R2_OHMS = 22000.0f; // bottom resistor to GND
constexpr float SERVO_VSENSE_ADC_REF_V = 5.0f;      // AVR ADC reference voltage.
// Default rail voltage calibration (x1000, multimeter / displayed); adjustable in the menu.
constexpr uint16_t SERVO_VSENSE_CAL_DEFAULT_PERMILLE = 958;
constexpr uint16_t SERVO_VSENSE_CAL_MIN_PERMILLE = 500;
constexpr uint16_t SERVO_VSENSE_CAL_MAX_PERMILLE = 1500;
// Must lie between the STD rail (typ. 4.8-6.0 V) and the HV rail (typ. 7.4-8.4 V).
constexpr float SERVO_VSENSE_HV_THRESHOLD_V = 6.6f; // At or above this, UI reports HV mode.
constexpr float SERVO_VSENSE_HV_HYSTERESIS_V = 0.4f; // Back to STD below threshold - hysteresis (6.2 V).
// Rail voltage filtering: N ADC reads averaged every SAMPLE_MS, then IIR smoothing.
// One ADC step is ~15 mV with the 47k/22k divider, so filtering is needed for 0.01 V display.
constexpr uint8_t SERVO_VSENSE_OVERSAMPLE = 8;
constexpr uint16_t SERVO_VSENSE_SAMPLE_MS = 20;
constexpr float SERVO_VSENSE_FILTER = 0.125f; // IIR weight per sample (time constant ~160 ms).
constexpr uint8_t BTN_UP_PIN = 2;
constexpr uint8_t BTN_DOWN_PIN = 3;
constexpr uint8_t BTN_SELECT_PIN = 5;
// Optional alert LED output. Set to 255 to disable.
constexpr uint8_t ALERT_LED_PIN = 4;
constexpr bool ALERT_LED_ACTIVE_HIGH = true;
constexpr bool ALERT_LED_FORCE_ON = false;
// Optional power mode indicator LEDs. Set pin to 255 to disable.
constexpr uint8_t STD_MODE_LED_PIN = 7;
constexpr uint8_t HV_MODE_LED_PIN = 8;
constexpr bool POWER_MODE_LED_ACTIVE_HIGH = true;
constexpr bool HV_MODE_LED_FORCE_ON = false;
constexpr uint16_t LED_STARTUP_TEST_MS = 500;
// External STD/HV mode switch input (to GND or VCC).
// Set MODE_SWITCH_PIN to 255 to disable and use ADC voltage detection.
constexpr uint8_t MODE_SWITCH_PIN = 255;
constexpr bool MODE_SWITCH_ACTIVE_LOW = true;
constexpr bool MODE_SWITCH_USE_PULLUP = true;

// Serial debug output for INA3221 communication checks.
constexpr bool SERIAL_DEBUG_ENABLED = true;
constexpr uint32_t SERIAL_DEBUG_BAUD = 115200;

// UI refresh rate and button debounce
constexpr uint16_t UI_REFRESH_MS = 80;       // OLED redraw period.
constexpr uint16_t RAIL_MODE_NOTICE_MS = 1500; // Full-screen STD/HV notice after a mode change (0 = off).
constexpr uint16_t BUTTON_DEBOUNCE_MS = 35;  // Debounce filter time.
constexpr uint16_t BUTTON_LONG_PRESS_MS = 700;
// UP/DOWN auto-repeat while held (menu navigation and value editing only).
constexpr uint16_t BUTTON_REPEAT_DELAY_MS = 400;    // Hold time before the first repeat.
constexpr uint16_t BUTTON_REPEAT_INTERVAL_MS = 100; // Period between repeats.
constexpr uint8_t BUTTON_REPEAT_FAST_AFTER = 10;    // Repeats before switching to fast step.
constexpr uint8_t BUTTON_REPEAT_FAST_MULTIPLIER = 10; // Step multiplier for pulse and burn cycles.
constexpr uint8_t GAUGE_DEADBAND_PERCENT = 1; // Ignore tiny +/- display jitter (% of span).
constexpr uint8_t GAUGE_MAX_STEP_PERCENT = 4; // Max display step per redraw (% of span).
// true: pressed = LOW (button to GND), false: pressed = HIGH
constexpr bool BUTTON_ACTIVE_LOW = true;
// true: enable internal pull-up resistors on button pins
constexpr bool BUTTON_USE_INTERNAL_PULLUP = true;

// INA3221 current monitor configuration
constexpr uint8_t INA3221_I2C_ADDRESS = 0x40;
constexpr float INA3221_SHUNT_OHMS_CH1 = 0.1f;
constexpr float INA3221_SHUNT_OHMS_CH2 = 0.1f;
constexpr float INA3221_SHUNT_OHMS_CH3 = 0.1f;
// Software calibration multipliers (1.0 = no correction).
constexpr float INA3221_CAL_FACTOR_CH1 = 1.0f;
constexpr float INA3221_CAL_FACTOR_CH2 = 1.0f;
constexpr float INA3221_CAL_FACTOR_CH3 = 1.0f;
constexpr uint16_t INA3221_REFRESH_MS = 200; // Sensor polling interval.
// Alert thresholds in milliamps (shown as WR/CR on LCD).
// For 0.1 ohm shunts (R100), keep thresholds below ~1.64 A measurement limit.
// Defaults, shared by all channels; adjustable in the menu (Warn / Crit).
constexpr uint16_t INA3221_WARN_MA_DEFAULT = 900;
constexpr uint16_t INA3221_CRIT_MA_DEFAULT = 1300;
constexpr uint16_t INA3221_ALERT_MA_MIN = 10;
constexpr uint16_t INA3221_ALERT_MA_MAX = 5000;
constexpr uint16_t INA3221_ALERT_MA_STEP = 10; // Fast step = x BUTTON_REPEAT_FAST_MULTIPLIER.
// Ignore alert flags for channels with effectively no bus voltage (floating/unwired).
constexpr float INA3221_ALERT_MIN_BUS_V = 0.5f;

// Servo pulse limits and edit behavior
constexpr uint16_t PULSE_MIN_LIMIT = 500;
constexpr uint16_t PULSE_MAX_LIMIT = 2500;
constexpr uint16_t PULSE_DEFAULT_MIN = 1000;
constexpr uint16_t PULSE_DEFAULT_MAX = 2000;
constexpr uint16_t PULSE_DEFAULT_CENTER = 1500;
constexpr uint16_t PULSE_STEP_US = 10;
constexpr uint16_t MIN_PULSE_SPAN_US = 100;
// Sweep mode behavior
constexpr uint16_t SWEEP_CYCLE_MIN_MS = 500;
constexpr uint16_t SWEEP_CYCLE_MAX_MS = 10000;
constexpr uint16_t SWEEP_CYCLE_DEFAULT_MS = 3000;
constexpr uint16_t SWEEP_CYCLE_STEP_MS = 500;
constexpr uint16_t BURN_CYCLES_MIN = 0;
constexpr uint16_t BURN_CYCLES_MAX = 9999;
constexpr uint16_t BURN_CYCLES_DEFAULT = 0;
constexpr uint16_t BURN_CYCLES_STEP = 10; // Fast step = x BUTTON_REPEAT_FAST_MULTIPLIER.

// EEPROM storage layout/version
constexpr uint8_t SETTINGS_VERSION = 6; // v5: centerPulseUs, v6: voltage calibration and alert thresholds.
constexpr int EEPROM_ADDR = 0; // Base EEPROM address for Settings struct.
} // namespace Config

#endif
