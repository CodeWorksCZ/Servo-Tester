#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H

#include <Arduino.h>

#include "app_types.h"

// Snapshot of one INA3221 channel for the channel table screen.
struct ChannelReading
{
  float currentmA;
  float busV;
  float droopV;
  float peakmA;
  bool warn;
  bool crit;
};

namespace DisplayUi
{
constexpr uint8_t CHANNEL_COUNT = 3;

// Initialize SSD1306 display object.
bool begin();
// Minimal boot splash while peripherals are initializing.
void drawBootScreen();
// Full-screen STD/HV notice shown briefly after the rail mode changes.
void drawRailModeNotice(bool hvMode, float servoRailVoltageV);
// Main status page: large pulse value, position bar, range and SWP counter.
void drawStatusScreen(
    uint16_t currentPulseUs,
    uint8_t positionPercent,
    uint16_t minPulseUs,
    uint16_t maxPulseUs,
    bool reverse,
    bool hvMode,
    float servoRailVoltageV,
    const char *modeLabel,
    bool showSwpCounter,
    uint32_t swpCounter,
    uint16_t burnCycles);
// Gauge-style servo position page (0-100%).
void drawGaugeScreen(uint8_t valuePercent, bool hvMode, float servoRailVoltageV, const char *modeLabel);
// Table of all INA3221 channels: current, bus voltage, droop and peak current.
void drawChannelsScreen(
    bool sensorReady,
    const ChannelReading channels[CHANNEL_COUNT],
    bool hvMode,
    float servoRailVoltageV,
    const char *modeLabel);
// Scrollable settings page with edit/navigation hints.
// railVoltageV is the rail voltage calibrated with the edited settings (live).
void drawSettingsScreen(uint8_t selectedMenuItem, bool editMode, const Settings &settings, float railVoltageV);
} // namespace DisplayUi

#endif
