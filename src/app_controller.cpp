#include "app_controller.h"

#include <Wire.h>

#include "config.h"
#include "display_ui.h"
#include "settings_store.h"

namespace
{
void debugSerialBegin()
{
  const uint16_t ubrr = static_cast<uint16_t>((F_CPU / 8UL / Config::SERIAL_DEBUG_BAUD) - 1UL);
  UCSR0A = _BV(U2X0);
  UBRR0H = static_cast<uint8_t>(ubrr >> 8);
  UBRR0L = static_cast<uint8_t>(ubrr);
  UCSR0B = _BV(TXEN0);
  UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
}

void debugSerialWrite(const char *text)
{
  while (*text != '\0')
  {
    while ((UCSR0A & _BV(UDRE0)) == 0)
    {
    }
    UDR0 = static_cast<uint8_t>(*text);
    ++text;
  }
}
} // namespace

const char *AppController::modeLabel() const
{
  // Short labels are used in the OLED header.
  if (controlMode_ == CONTROL_POT)
  {
    return "POT";
  }

  if (controlMode_ == CONTROL_CENTER)
  {
    return "CEN";
  }

  return "SWP";
}

uint8_t AppController::pulseToPercent(const uint16_t pulseUs, const Settings &settings) const
{
  // Convert pulse range to 0..100 for gauge screen.
  if (settings.maxPulseUs <= settings.minPulseUs)
  {
    return 0;
  }

  const long percent = map(pulseUs, settings.minPulseUs, settings.maxPulseUs, 0, 100);
  if (percent < 0)
  {
    return 0;
  }

  if (percent > 100)
  {
    return 100;
  }

  return static_cast<uint8_t>(percent);
}

uint16_t AppController::stabilizeDisplayPulseUs(const uint16_t rawPulseUs, const Settings &settings)
{
  // First sample initializes the filter to current value.
  if (!displayPulseInitialized_)
  {
    displayPulseUs_ = rawPulseUs;
    displayPulseInitialized_ = true;
    return displayPulseUs_;
  }

  if (settings.maxPulseUs <= settings.minPulseUs)
  {
    displayPulseUs_ = rawPulseUs;
    return displayPulseUs_;
  }

  const int16_t spanUs = static_cast<int16_t>(settings.maxPulseUs - settings.minPulseUs);
  int16_t deadbandUs = (spanUs * static_cast<int16_t>(Config::GAUGE_DEADBAND_PERCENT)) / 100;
  int16_t maxStepUs = (spanUs * static_cast<int16_t>(Config::GAUGE_MAX_STEP_PERCENT)) / 100;
  if (deadbandUs < 1)
  {
    deadbandUs = 1;
  }
  if (maxStepUs < 1)
  {
    maxStepUs = 1;
  }

  const int16_t diff = static_cast<int16_t>(rawPulseUs) - static_cast<int16_t>(displayPulseUs_);
  if (abs(diff) <= deadbandUs)
  {
    // Ignore tiny oscillations from ADC/pot noise.
    return displayPulseUs_;
  }

  // Smooth toward target while limiting per-frame movement.
  int16_t step = diff / 3;
  if (step == 0)
  {
    step = (diff > 0) ? 1 : -1;
  }

  if (step > maxStepUs)
  {
    step = maxStepUs;
  }
  else if (step < -maxStepUs)
  {
    step = -maxStepUs;
  }

  int16_t next = static_cast<int16_t>(displayPulseUs_) + step;
  if (next < static_cast<int16_t>(settings.minPulseUs))
  {
    next = settings.minPulseUs;
  }
  else if (next > static_cast<int16_t>(settings.maxPulseUs))
  {
    next = settings.maxPulseUs;
  }

  displayPulseUs_ = static_cast<uint16_t>(next);
  return displayPulseUs_;
}

void AppController::drawUi()
{
  if (!displayReady_)
  {
    // Skip all rendering if display init failed.
    return;
  }

  if (railNoticeActive_)
  {
    // Full-screen STD/HV notice after a rail mode change (wrap-safe timeout).
    if (static_cast<long>(millis() - railNoticeUntilMs_) < 0)
    {
      DisplayUi::drawRailModeNotice(hvMode_, servoRailVoltageV_);
      return;
    }
    railNoticeActive_ = false;
  }

  if (uiMode_ == UI_STATUS)
  {
    const uint8_t positionPercent = pulseToPercent(displayPulseUs_, savedSettings_);
    if (statusScreen_ == SCREEN_DEFAULT)
    {
      DisplayUi::drawStatusScreen(
          displayPulseUs_,
          positionPercent,
          savedSettings_.minPulseUs,
          savedSettings_.maxPulseUs,
          savedSettings_.reverse,
          hvMode_,
          servoRailVoltageV_,
          modeLabel(),
          controlMode_ == CONTROL_SWEEP,
          sweepCycleCounter_,
          savedSettings_.burnCycles);
    }
    else if (statusScreen_ == SCREEN_GAUGE)
    {
      DisplayUi::drawGaugeScreen(
          positionPercent,
          hvMode_,
          servoRailVoltageV_,
          modeLabel());
    }
    else
    {
      const ChannelReading channels[DisplayUi::CHANNEL_COUNT] = {
          {inaMonitor_.ch1mA(), inaMonitor_.busCh1V(), inaMonitor_.droopCh1V(), inaMonitor_.peakCh1mA(),
           inaMonitor_.warnCh1(), inaMonitor_.critCh1()},
          {inaMonitor_.ch2mA(), inaMonitor_.busCh2V(), inaMonitor_.droopCh2V(), inaMonitor_.peakCh2mA(),
           inaMonitor_.warnCh2(), inaMonitor_.critCh2()},
          {inaMonitor_.ch3mA(), inaMonitor_.busCh3V(), inaMonitor_.droopCh3V(), inaMonitor_.peakCh3mA(),
           inaMonitor_.warnCh3(), inaMonitor_.critCh3()},
      };
      DisplayUi::drawChannelsScreen(
          inaMonitor_.ready(),
          channels,
          hvMode_,
          servoRailVoltageV_,
          modeLabel());
    }

    return;
  }

  DisplayUi::drawSettingsScreen(
      selectedMenuItem_,
      uiMode_ == UI_MENU_EDIT,
      editSettings_,
      menuRailVoltageV());
}

void AppController::cycleStatusScreen()
{
  // Rotate STATUS -> GAUGE -> CHANNELS -> STATUS.
  statusScreen_ = static_cast<StatusScreen>((statusScreen_ + 1) % SCREEN_COUNT);
}

void AppController::resetSweepState()
{
  // Start SWP mode from min pulse and clear cycle counter.
  sweepPulseUs_ = savedSettings_.minPulseUs;
  sweepDirection_ = 1;
  sweepCycleCounter_ = 0;
  sweepReachedMax_ = false;
  sweepBurnDone_ = false;
  sweepTravelAccum_ = 0;
  lastSweepUpdateMs_ = millis();
}

void AppController::cycleControlMode(const int8_t direction)
{
  // Circular mode switch with UP/DOWN buttons.
  int8_t nextMode = static_cast<int8_t>(controlMode_) + direction;
  if (nextMode < 0)
  {
    nextMode = static_cast<int8_t>(CONTROL_COUNT - 1);
  }
  else if (nextMode >= static_cast<int8_t>(CONTROL_COUNT))
  {
    nextMode = 0;
  }

  const ControlMode previousMode = controlMode_;
  controlMode_ = static_cast<ControlMode>(nextMode);
  if (controlMode_ != previousMode)
  {
    // Counter is mode-local, reset when leaving/entering modes.
    sweepCycleCounter_ = 0;
    sweepReachedMax_ = false;
    sweepBurnDone_ = false;
  }

  if (controlMode_ == CONTROL_SWEEP)
  {
    resetSweepState();
  }
  else if (controlMode_ == CONTROL_POT)
  {
    // Start the pot filter from the current knob position, not stale state.
    potFilterReady_ = false;
  }
}

void AppController::enterSettingsMenu()
{
  // Work on a copy, commit only when user selects Save.
  editSettings_ = savedSettings_;
  railMenuRefresh_ = true;
  selectedMenuItem_ = MENU_MIN_PULSE;
  uiMode_ = UI_MENU_NAVIGATION;
}

void AppController::exitSettingsMenu(const bool save)
{
  if (save)
  {
    // Apply and persist edited settings.
    savedSettings_ = editSettings_;
    SettingsStore::save(savedSettings_);
    inaMonitor_.setThresholds(savedSettings_.warnmA, savedSettings_.critmA);

    if (controlMode_ == CONTROL_SWEEP)
    {
      resetSweepState();
    }
  }

  uiMode_ = UI_STATUS;
}

void AppController::adjustCurrentSetting(const int8_t direction, const bool fast)
{
  // Apply bounded edits per selected menu item. Fast step is used for long holds.
  const uint8_t multiplier = fast ? Config::BUTTON_REPEAT_FAST_MULTIPLIER : 1;
  const long delta = static_cast<long>(direction) * Config::PULSE_STEP_US * multiplier;

  if (selectedMenuItem_ == MENU_MIN_PULSE)
  {
    const uint16_t maxAllowed = editSettings_.maxPulseUs - Config::MIN_PULSE_SPAN_US;
    long candidate = static_cast<long>(editSettings_.minPulseUs) + delta;

    if (candidate < Config::PULSE_MIN_LIMIT)
    {
      candidate = Config::PULSE_MIN_LIMIT;
    }

    if (candidate > maxAllowed)
    {
      candidate = maxAllowed;
    }

    editSettings_.minPulseUs = static_cast<uint16_t>(candidate);
    // Keep center inside the range.
    if (editSettings_.centerPulseUs < editSettings_.minPulseUs)
    {
      editSettings_.centerPulseUs = editSettings_.minPulseUs;
    }
    return;
  }

  if (selectedMenuItem_ == MENU_CENTER_PULSE)
  {
    long candidate = static_cast<long>(editSettings_.centerPulseUs) + delta;

    if (candidate < editSettings_.minPulseUs)
    {
      candidate = editSettings_.minPulseUs;
    }

    if (candidate > editSettings_.maxPulseUs)
    {
      candidate = editSettings_.maxPulseUs;
    }

    editSettings_.centerPulseUs = static_cast<uint16_t>(candidate);
    return;
  }

  if (selectedMenuItem_ == MENU_MAX_PULSE)
  {
    const uint16_t minAllowed = editSettings_.minPulseUs + Config::MIN_PULSE_SPAN_US;
    long candidate = static_cast<long>(editSettings_.maxPulseUs) + delta;

    if (candidate > Config::PULSE_MAX_LIMIT)
    {
      candidate = Config::PULSE_MAX_LIMIT;
    }

    if (candidate < minAllowed)
    {
      candidate = minAllowed;
    }

    editSettings_.maxPulseUs = static_cast<uint16_t>(candidate);
    // Keep center inside the range.
    if (editSettings_.centerPulseUs > editSettings_.maxPulseUs)
    {
      editSettings_.centerPulseUs = editSettings_.maxPulseUs;
    }
    return;
  }

  if (selectedMenuItem_ == MENU_VOLT_CAL)
  {
    // 1 permille per step (10 when fast), i.e. about 5 mV at 5 V.
    long candidate = static_cast<long>(editSettings_.voltCalPermille) + static_cast<long>(direction) * multiplier;
    if (candidate < Config::SERVO_VSENSE_CAL_MIN_PERMILLE)
    {
      candidate = Config::SERVO_VSENSE_CAL_MIN_PERMILLE;
    }
    if (candidate > Config::SERVO_VSENSE_CAL_MAX_PERMILLE)
    {
      candidate = Config::SERVO_VSENSE_CAL_MAX_PERMILLE;
    }
    editSettings_.voltCalPermille = static_cast<uint16_t>(candidate);
    railMenuRefresh_ = true; // Show the effect of each step immediately.
    return;
  }

  if (selectedMenuItem_ == MENU_WARN_MA || selectedMenuItem_ == MENU_CRIT_MA)
  {
    // Warn must stay <= Crit; editing one pushes the other along.
    const long step = static_cast<long>(direction) * Config::INA3221_ALERT_MA_STEP * multiplier;
    uint16_t &value = (selectedMenuItem_ == MENU_WARN_MA) ? editSettings_.warnmA : editSettings_.critmA;
    long candidate = static_cast<long>(value) + step;
    if (candidate < Config::INA3221_ALERT_MA_MIN)
    {
      candidate = Config::INA3221_ALERT_MA_MIN;
    }
    if (candidate > Config::INA3221_ALERT_MA_MAX)
    {
      candidate = Config::INA3221_ALERT_MA_MAX;
    }
    value = static_cast<uint16_t>(candidate);
    if (editSettings_.warnmA > editSettings_.critmA)
    {
      if (selectedMenuItem_ == MENU_WARN_MA)
      {
        editSettings_.critmA = editSettings_.warnmA;
      }
      else
      {
        editSettings_.warnmA = editSettings_.critmA;
      }
    }
    return;
  }

  if (selectedMenuItem_ == MENU_SWEEP_CYCLE)
  {
    long candidate = static_cast<long>(editSettings_.sweepCycleMs) +
                     static_cast<long>(direction) * Config::SWEEP_CYCLE_STEP_MS;

    if (candidate < Config::SWEEP_CYCLE_MIN_MS)
    {
      candidate = Config::SWEEP_CYCLE_MIN_MS;
    }

    if (candidate > Config::SWEEP_CYCLE_MAX_MS)
    {
      candidate = Config::SWEEP_CYCLE_MAX_MS;
    }

    editSettings_.sweepCycleMs = static_cast<uint16_t>(candidate);
    return;
  }

  if (selectedMenuItem_ == MENU_BURN_CYCLES)
  {
    long candidate = static_cast<long>(editSettings_.burnCycles) +
                     static_cast<long>(direction) * Config::BURN_CYCLES_STEP * multiplier;

    if (candidate < Config::BURN_CYCLES_MIN)
    {
      candidate = Config::BURN_CYCLES_MIN;
    }

    if (candidate > Config::BURN_CYCLES_MAX)
    {
      candidate = Config::BURN_CYCLES_MAX;
    }

    editSettings_.burnCycles = static_cast<uint16_t>(candidate);
  }
}

void AppController::updateServoOutput(const unsigned long nowMs)
{
  // Live preview: while a pulse value is being edited, drive the servo to it
  // so end stops and neutral can be found by watching the servo.
  if (uiMode_ == UI_MENU_EDIT &&
      (selectedMenuItem_ == MENU_MIN_PULSE || selectedMenuItem_ == MENU_CENTER_PULSE ||
       selectedMenuItem_ == MENU_MAX_PULSE))
  {
    currentPulseUs_ = (selectedMenuItem_ == MENU_MIN_PULSE)      ? editSettings_.minPulseUs
                      : (selectedMenuItem_ == MENU_CENTER_PULSE) ? editSettings_.centerPulseUs
                                                                 : editSettings_.maxPulseUs;
    servoOutput_.writeMicroseconds(currentPulseUs_);
    stabilizeDisplayPulseUs(currentPulseUs_, savedSettings_);
    return;
  }

  // Three independent output strategies: POT, CENTER, SWEEP.
  if (controlMode_ == CONTROL_POT)
  {
    // Two linear halves: knob min..mid -> min..center, mid..max -> center..max,
    // so the knob midpoint always gives the configured neutral pulse.
    constexpr long potMax = 1023L * Config::POT_OVERSAMPLE;
    constexpr long potMid = potMax / 2;
    const long potValue = readPotFiltered();
    const long control = savedSettings_.reverse ? (potMax - potValue) : potValue;
    if (control <= potMid)
    {
      currentPulseUs_ = static_cast<uint16_t>(map(control, 0, potMid, savedSettings_.minPulseUs, savedSettings_.centerPulseUs));
    }
    else
    {
      currentPulseUs_ = static_cast<uint16_t>(map(control, potMid, potMax, savedSettings_.centerPulseUs, savedSettings_.maxPulseUs));
    }
  }
  else if (controlMode_ == CONTROL_CENTER)
  {
    currentPulseUs_ = savedSettings_.centerPulseUs;
  }
  else
  {
    if (sweepBurnDone_)
    {
      currentPulseUs_ = savedSettings_.centerPulseUs;
      servoOutput_.writeMicroseconds(currentPulseUs_);
      stabilizeDisplayPulseUs(currentPulseUs_, savedSettings_);
      return;
    }

    if (sweepPulseUs_ < savedSettings_.minPulseUs)
    {
      sweepPulseUs_ = savedSettings_.minPulseUs;
      sweepDirection_ = 1;
      sweepReachedMax_ = false;
    }
    else if (sweepPulseUs_ > savedSettings_.maxPulseUs)
    {
      sweepPulseUs_ = savedSettings_.maxPulseUs;
      sweepDirection_ = -1;
      sweepReachedMax_ = true;
    }

    // Time-based sweep: travel distance follows real elapsed time, so slow loop
    // iterations (e.g. OLED redraw) do not stretch the configured cycle time.
    // One full cycle covers 2 * span us in sweepCycleMs; the remainder of the
    // division is carried over to avoid long-term drift.
    const uint16_t cycleMs = savedSettings_.sweepCycleMs;
    unsigned long elapsedMs = nowMs - lastSweepUpdateMs_;
    lastSweepUpdateMs_ = nowMs;
    if (elapsedMs > cycleMs)
    {
      elapsedMs = cycleMs; // Bound catch-up after long stalls.
    }

    // 16x16 -> 32 bit multiply; elapsed <= 10000 ms, 2 * span <= 4000 us.
    const uint16_t fullTravelUs = static_cast<uint16_t>((savedSettings_.maxPulseUs - savedSettings_.minPulseUs) * 2U);
    sweepTravelAccum_ += static_cast<uint32_t>(static_cast<uint16_t>(elapsedMs)) * fullTravelUs;
    // Bounded by elapsedMs <= cycleMs, so travel is at most 2 * span (fits 16 bits).
    uint16_t travelUs = static_cast<uint16_t>(sweepTravelAccum_ / cycleMs);
    sweepTravelAccum_ %= cycleMs;

    // Advance by travelUs, bouncing between limits.
    while (travelUs > 0 && !sweepBurnDone_)
    {
      if (sweepDirection_ > 0)
      {
        const uint16_t roomUs = savedSettings_.maxPulseUs - sweepPulseUs_;
        if (travelUs < roomUs)
        {
          sweepPulseUs_ += travelUs;
          break;
        }
        travelUs -= roomUs;
        sweepPulseUs_ = savedSettings_.maxPulseUs;
        sweepDirection_ = -1;
        sweepReachedMax_ = true;
      }
      else
      {
        const uint16_t roomUs = sweepPulseUs_ - savedSettings_.minPulseUs;
        if (travelUs < roomUs)
        {
          sweepPulseUs_ -= travelUs;
          break;
        }
        travelUs -= roomUs;
        sweepPulseUs_ = savedSettings_.minPulseUs;
        sweepDirection_ = 1;
        if (sweepReachedMax_ && sweepCycleCounter_ < UINT32_MAX)
        {
          // Count one completed round-trip after MAX was reached.
          ++sweepCycleCounter_;
          if (savedSettings_.burnCycles > 0 && sweepCycleCounter_ >= savedSettings_.burnCycles)
          {
            sweepBurnDone_ = true;
          }
        }
        sweepReachedMax_ = false;
      }
    }

    currentPulseUs_ = sweepPulseUs_;
  }

  servoOutput_.writeMicroseconds(currentPulseUs_);
  // Filtering is applied only to rendered values, not to servo output.
  stabilizeDisplayPulseUs(currentPulseUs_, savedSettings_);
}

uint16_t AppController::readPotFiltered()
{
  // 1) Oversample: sum of N reads lowers ADC noise and adds resolution.
  static_assert(Config::POT_OVERSAMPLE <= 4, "Oversampled value << 4 must fit in 16 bits");
  constexpr uint16_t potMax = 1023U * Config::POT_OVERSAMPLE;
  uint16_t sum = 0;
  for (uint8_t i = 0; i < Config::POT_OVERSAMPLE; ++i)
  {
    sum += static_cast<uint16_t>(analogRead(Config::POT_PIN));
  }

  // 2) IIR low-pass in 1/16 fixed point so the output settles exactly.
  const uint16_t targetQ4 = sum << 4;
  if (!potFilterReady_)
  {
    potFilterQ4_ = targetQ4;
    potApplied_ = sum;
    potFilterReady_ = true;
  }
  else
  {
    const int32_t diff = static_cast<int32_t>(targetQ4) - static_cast<int32_t>(potFilterQ4_);
    potFilterQ4_ = static_cast<uint16_t>(static_cast<int32_t>(potFilterQ4_) + (diff >> Config::POT_FILTER_SHIFT));
  }
  const uint16_t filtered = static_cast<uint16_t>((potFilterQ4_ + 8U) >> 4);

  // 3) Hysteresis: apply only changes larger than the noise band,
  //    but always snap to the end stops so the full range is reachable.
  const uint16_t delta = (filtered > potApplied_) ? (filtered - potApplied_) : (potApplied_ - filtered);
  if (delta > Config::POT_HYSTERESIS)
  {
    potApplied_ = filtered;
  }
  else if (filtered <= Config::POT_HYSTERESIS)
  {
    potApplied_ = 0;
  }
  else if (filtered >= potMax - Config::POT_HYSTERESIS)
  {
    potApplied_ = potMax;
  }

  return potApplied_;
}

float AppController::menuRailVoltageV()
{
  // Display hysteresis for the Volt cal item: change the shown value only when
  // the reading moves a full 0.01 V away, so the last digit does not flicker.
  // A calibration edit forces an immediate refresh.
  const float centiV = calibratedRailVoltageV(editSettings_) * 100.0f;
  const float diff = centiV - static_cast<float>(railMenuCentiV_);
  if (railMenuRefresh_ || diff >= 1.0f || diff <= -1.0f)
  {
    railMenuCentiV_ = (centiV > 0.0f) ? static_cast<uint16_t>(centiV + 0.5f) : 0;
    railMenuRefresh_ = false;
  }
  return static_cast<float>(railMenuCentiV_) * 0.01f;
}

float AppController::calibratedRailVoltageV(const Settings &settings) const
{
  return railRawVoltageV_ * static_cast<float>(settings.voltCalPermille) * 0.001f;
}

float AppController::readServoRailVoltageV() const
{
  // ADC divider reconstruction to servo rail voltage (uncalibrated),
  // averaged over several reads to reduce ADC noise.
  uint16_t sum = 0;
  for (uint8_t i = 0; i < Config::SERVO_VSENSE_OVERSAMPLE; ++i)
  {
    sum += static_cast<uint16_t>(analogRead(Config::SERVO_VSENSE_PIN));
  }
  const float adcV = (static_cast<float>(sum) * Config::SERVO_VSENSE_ADC_REF_V) /
                     (1023.0f * Config::SERVO_VSENSE_OVERSAMPLE);
  const float ratio = (Config::SERVO_VSENSE_R1_OHMS + Config::SERVO_VSENSE_R2_OHMS) / Config::SERVO_VSENSE_R2_OHMS;
  return adcV * ratio;
}

void AppController::updateAlertLed() const
{
  if (Config::ALERT_LED_PIN == 255)
  {
    return;
  }

  const bool alertActive = Config::ALERT_LED_FORCE_ON ||
                           (inaMonitor_.ready() &&
                           (inaMonitor_.warnCh1() || inaMonitor_.warnCh2() || inaMonitor_.warnCh3() ||
                            inaMonitor_.critCh1() || inaMonitor_.critCh2() || inaMonitor_.critCh3()));

  const bool pinLevel = Config::ALERT_LED_ACTIVE_HIGH ? alertActive : !alertActive;
  digitalWrite(Config::ALERT_LED_PIN, pinLevel ? HIGH : LOW);
}

void AppController::updatePowerModeLeds() const
{
  const bool stdOn = !hvMode_;
  const bool hvOn = Config::HV_MODE_LED_FORCE_ON || hvMode_;
  const bool stdLevel = Config::POWER_MODE_LED_ACTIVE_HIGH ? stdOn : !stdOn;
  const bool hvLevel = Config::POWER_MODE_LED_ACTIVE_HIGH ? hvOn : !hvOn;

  if (Config::STD_MODE_LED_PIN != 255)
  {
    digitalWrite(Config::STD_MODE_LED_PIN, stdLevel ? HIGH : LOW);
  }
  if (Config::HV_MODE_LED_PIN != 255)
  {
    digitalWrite(Config::HV_MODE_LED_PIN, hvLevel ? HIGH : LOW);
  }
}

void AppController::handleUiInput(const ButtonEvent upEvent, const ButtonEvent downEvent, const bool selectShortPress, const bool selectLongPress)
{
  // Press edges only (no auto-repeat) for actions that must not repeat while held.
  const bool upEdge = upEvent == BUTTON_PRESS;
  const bool downEdge = downEvent == BUTTON_PRESS;
  // Press edge or auto-repeat, for menu navigation and value editing.
  const bool upPressed = upEvent == BUTTON_PRESS || upEvent == BUTTON_REPEAT;
  const bool downPressed = downEvent == BUTTON_PRESS || downEvent == BUTTON_REPEAT;
  // On the CHAN screen DOWN is dual-use: short tap = previous mode (on release),
  // hold for BUTTON_LONG_PRESS_MS = reset MAX and dV.
  const bool downDualUse = statusScreen_ == SCREEN_CHANNELS;
  constexpr uint8_t resetRepeatCount =
      1 + (Config::BUTTON_LONG_PRESS_MS - Config::BUTTON_REPEAT_DELAY_MS) / Config::BUTTON_REPEAT_INTERVAL_MS;

  // Input behavior depends on current UI mode.
  switch (uiMode_)
  {
  case UI_STATUS:
    if (selectLongPress)
    {
      enterSettingsMenu();
    }
    else if (upEdge)
    {
      cycleControlMode(1);
    }
    else if (downDualUse ? (downEvent == BUTTON_TAP_RELEASE) : downEdge)
    {
      cycleControlMode(-1);
    }
    else if (downDualUse && downEvent == BUTTON_REPEAT && buttonDown_.repeatCount == resetRepeatCount)
    {
      inaMonitor_.resetPeaks();
    }
    else if (selectShortPress)
    {
      cycleStatusScreen();
    }
    break;

  case UI_MENU_NAVIGATION:
  case UI_MENU_EDIT:
    if (selectLongPress)
    {
      // Long press anywhere in the menu: save and exit.
      exitSettingsMenu(true);
      break;
    }
    if (uiMode_ == UI_MENU_EDIT)
    {
      if (selectedMenuItem_ == MENU_REVERSE)
      {
        if (upEdge || downEdge || selectShortPress)
        {
          editSettings_.reverse = editSettings_.reverse ? 0 : 1;
          uiMode_ = UI_MENU_NAVIGATION;
        }
      }
      else
      {
        if (upPressed)
        {
          adjustCurrentSetting(1, buttonUp_.repeatCount >= Config::BUTTON_REPEAT_FAST_AFTER);
        }

        if (downPressed)
        {
          adjustCurrentSetting(-1, buttonDown_.repeatCount >= Config::BUTTON_REPEAT_FAST_AFTER);
        }

        if (selectShortPress)
        {
          uiMode_ = UI_MENU_NAVIGATION;
        }
      }
      break;
    }

    if (upPressed)
    {
      if (selectedMenuItem_ == 0)
      {
        selectedMenuItem_ = static_cast<uint8_t>(MENU_ITEM_COUNT - 1);
      }
      else
      {
        --selectedMenuItem_;
      }
    }

    if (downPressed)
    {
      selectedMenuItem_ = static_cast<uint8_t>((selectedMenuItem_ + 1) % MENU_ITEM_COUNT);
    }

    if (selectShortPress)
    {
      if (selectedMenuItem_ == MENU_SAVE_EXIT)
      {
        exitSettingsMenu(true);
      }
      else if (selectedMenuItem_ == MENU_CANCEL)
      {
        exitSettingsMenu(false);
      }
      else
      {
        uiMode_ = UI_MENU_EDIT;
      }
    }
    break;
  }
}

void AppController::begin()
{
  if (Config::SERIAL_DEBUG_ENABLED)
  {
    debugSerialBegin();
  }

  // Load validated settings and initialize runtime defaults.
  savedSettings_ = SettingsStore::load();
  currentPulseUs_ = savedSettings_.minPulseUs;
  sweepPulseUs_ = savedSettings_.minPulseUs;
  displayPulseUs_ = savedSettings_.minPulseUs;
  displayPulseInitialized_ = true;

  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  // Recover from locked I2C lines without full MCU reset.
  Wire.setWireTimeout(25000, true);
#endif

  displayReady_ = DisplayUi::begin();
  if (displayReady_)
  {
    DisplayUi::drawBootScreen();
  }

  servoOutput_.attach(Config::SERVO_PIN, Config::PULSE_MIN_LIMIT, Config::PULSE_MAX_LIMIT);
  pinMode(Config::POT_PIN, INPUT);
  pinMode(Config::SERVO_VSENSE_PIN, INPUT);

  ButtonInput::init(buttonUp_, Config::BTN_UP_PIN);
  ButtonInput::init(buttonDown_, Config::BTN_DOWN_PIN);
  ButtonInput::init(buttonSelect_, Config::BTN_SELECT_PIN);
  if (Config::ALERT_LED_PIN != 255)
  {
    pinMode(Config::ALERT_LED_PIN, OUTPUT);
    const bool idleLevel = Config::ALERT_LED_ACTIVE_HIGH ? false : true;
    digitalWrite(Config::ALERT_LED_PIN, idleLevel ? HIGH : LOW);
  }
  if (Config::STD_MODE_LED_PIN != 255)
  {
    pinMode(Config::STD_MODE_LED_PIN, OUTPUT);
    digitalWrite(Config::STD_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? LOW : HIGH);
  }
  if (Config::HV_MODE_LED_PIN != 255)
  {
    pinMode(Config::HV_MODE_LED_PIN, OUTPUT);
    digitalWrite(Config::HV_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? LOW : HIGH);
  }

  if (Config::LED_STARTUP_TEST_MS > 0)
  {
    if (Config::ALERT_LED_PIN != 255)
    {
      digitalWrite(Config::ALERT_LED_PIN, Config::ALERT_LED_ACTIVE_HIGH ? HIGH : LOW);
    }
    if (Config::STD_MODE_LED_PIN != 255)
    {
      digitalWrite(Config::STD_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? HIGH : LOW);
    }
    if (Config::HV_MODE_LED_PIN != 255)
    {
      digitalWrite(Config::HV_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? HIGH : LOW);
    }
    delay(Config::LED_STARTUP_TEST_MS);
    if (Config::ALERT_LED_PIN != 255)
    {
      digitalWrite(Config::ALERT_LED_PIN, Config::ALERT_LED_ACTIVE_HIGH ? LOW : HIGH);
    }
    if (Config::STD_MODE_LED_PIN != 255)
    {
      digitalWrite(Config::STD_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? LOW : HIGH);
    }
    if (Config::HV_MODE_LED_PIN != 255)
    {
      digitalWrite(Config::HV_MODE_LED_PIN, Config::POWER_MODE_LED_ACTIVE_HIGH ? LOW : HIGH);
    }
  }

  if (Config::MODE_SWITCH_PIN != 255)
  {
    pinMode(Config::MODE_SWITCH_PIN, Config::MODE_SWITCH_USE_PULLUP ? INPUT_PULLUP : INPUT);
  }

  inaMonitor_.setThresholds(savedSettings_.warnmA, savedSettings_.critmA);
  inaMonitor_.begin(Wire);
  if (Config::SERIAL_DEBUG_ENABLED)
  {
    debugSerialWrite(inaMonitor_.ready() ? "INA3221 OK\r\n" : "INA3221 NOT FOUND\r\n");
  }

  // Short startup delay to let peripherals stabilize visually/electrically.
  delay(600);
}

void AppController::update()
{
  // Single main-loop tick for sensing, control, and rendering.
  const unsigned long nowMs = millis();

  // Rail voltage is always measured for the OLED header, even with a mode switch.
  if (!railFilterReady_ || (nowMs - lastRailSampleMs_) >= Config::SERVO_VSENSE_SAMPLE_MS)
  {
    lastRailSampleMs_ = nowMs;
    const float sampleV = readServoRailVoltageV();
    if (!railFilterReady_)
    {
      // First sample initializes the filter, so STD/HV is correct right after boot.
      railRawVoltageV_ = sampleV;
      railFilterReady_ = true;
    }
    else
    {
      railRawVoltageV_ += (sampleV - railRawVoltageV_) * Config::SERVO_VSENSE_FILTER;
    }
  }
  servoRailVoltageV_ = calibratedRailVoltageV(savedSettings_);

  const bool previousHvMode = hvMode_;
  if (Config::MODE_SWITCH_PIN != 255)
  {
    // Optional discrete STD/HV switch input.
    const bool modeReading = Config::MODE_SWITCH_ACTIVE_LOW ? (digitalRead(Config::MODE_SWITCH_PIN) == LOW)
                                                            : (digitalRead(Config::MODE_SWITCH_PIN) == HIGH);
    hvMode_ = modeReading;
  }
  else
  {
    // Automatic mode detection from measured servo rail voltage.
    if (hvMode_)
    {
      hvMode_ = servoRailVoltageV_ >=
                (Config::SERVO_VSENSE_HV_THRESHOLD_V - Config::SERVO_VSENSE_HV_HYSTERESIS_V);
    }
    else
    {
      hvMode_ = servoRailVoltageV_ >= Config::SERVO_VSENSE_HV_THRESHOLD_V;
    }
  }
  if (hvMode_ != previousHvMode && Config::RAIL_MODE_NOTICE_MS > 0)
  {
    // Rail mode changed: show the full-screen notice for a while.
    railNoticeUntilMs_ = nowMs + Config::RAIL_MODE_NOTICE_MS;
    railNoticeActive_ = true;
    lastUiDrawMs_ = nowMs - Config::UI_REFRESH_MS; // Redraw right away.
  }

  const ButtonEvent upEvent = ButtonInput::updatePressed(buttonUp_, nowMs);
  const ButtonEvent downEvent = ButtonInput::updatePressed(buttonDown_, nowMs);

  bool selectShortPress = false;
  bool selectLongPress = false;
  ButtonInput::updateSelectEvents(buttonSelect_, nowMs, selectShortPress, selectLongPress);

  updateServoOutput(nowMs);
  inaMonitor_.update(nowMs);
  updateAlertLed();
  updatePowerModeLeds();
  handleUiInput(upEvent, downEvent, selectShortPress, selectLongPress);

  if ((nowMs - lastUiDrawMs_) >= Config::UI_REFRESH_MS || upEvent != BUTTON_NONE || downEvent != BUTTON_NONE ||
      selectShortPress || selectLongPress)
  {
    drawUi();
    lastUiDrawMs_ = nowMs;
  }
}
