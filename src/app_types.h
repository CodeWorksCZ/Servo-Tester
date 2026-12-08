#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <Arduino.h>

// Persisted user settings stored in EEPROM.
struct Settings
{
  uint8_t version;        // Settings structure version for migration/validation.
  uint16_t minPulseUs;    // Servo minimum pulse width in microseconds.
  uint16_t maxPulseUs;    // Servo maximum pulse width in microseconds.
  uint16_t centerPulseUs; // Servo neutral pulse (CENTER mode, POT knob midpoint).
  uint8_t reverse;        // 0 = normal, 1 = reversed potentiometer direction.
  uint16_t sweepCycleMs;  // Target duration for one full sweep cycle.
  uint16_t burnCycles;    // 0 = infinite SWEEP, otherwise stop after this many cycles.
  uint16_t voltCalPermille; // Rail voltage calibration x1000 (multimeter / displayed).
  uint16_t warnmA;        // Current warning threshold, all INA3221 channels.
  uint16_t critmA;        // Current critical threshold, all INA3221 channels.
};

// Debounced button runtime state.
struct ButtonState
{
  uint8_t pin;                 // Physical input pin.
  bool stablePressed;          // Debounced pressed/released state.
  bool lastReading;            // Raw sampled state from previous loop.
  unsigned long lastDebounceMs; // Last timestamp when raw state changed.
  unsigned long pressedSinceMs; // Timestamp when button became pressed.
  bool longPressSent;           // Prevents repeated long-press events.
  unsigned long nextRepeatMs;   // Next auto-repeat event time while held (UP/DOWN).
  uint8_t repeatCount;          // Auto-repeat events emitted during current hold.
};

// Event returned by ButtonInput::updatePressed().
enum ButtonEvent : uint8_t
{
  BUTTON_NONE = 0,
  BUTTON_PRESS = 1,  // Stable press edge.
  BUTTON_REPEAT = 2, // Auto-repeat while the button is held.
  BUTTON_TAP_RELEASE = 3 // Released before the first auto-repeat (short tap).
};

// Top-level UI state.
enum UiMode : uint8_t
{
  UI_STATUS = 0,
  UI_MENU_NAVIGATION = 1,
  UI_MENU_EDIT = 2
};

// Editable settings menu items.
enum MenuItem : uint8_t
{
  MENU_MIN_PULSE = 0,
  MENU_CENTER_PULSE = 1,
  MENU_MAX_PULSE = 2,
  MENU_REVERSE = 3,
  MENU_SWEEP_CYCLE = 4,
  MENU_BURN_CYCLES = 5,
  MENU_VOLT_CAL = 6,
  MENU_WARN_MA = 7,
  MENU_CRIT_MA = 8,
  MENU_SAVE_EXIT = 9,
  MENU_CANCEL = 10,
  MENU_ITEM_COUNT = 11
};

// Pages visible from the status screen cycle.
enum StatusScreen : uint8_t
{
  SCREEN_DEFAULT = 0,
  SCREEN_GAUGE = 1,
  SCREEN_CHANNELS = 2, // INA3221 table: current, bus voltage, droop, peak.
  SCREEN_COUNT = 3
};

// Servo output control strategies.
enum ControlMode : uint8_t
{
  CONTROL_POT = 0,
  CONTROL_CENTER = 1,
  CONTROL_SWEEP = 2,
  CONTROL_COUNT = 3
};

#endif
