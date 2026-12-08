#include "display_ui.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "app_types.h"
#include "config.h"
#include "lang.h"

namespace
{
// Software SPI SSD1306 instance.
Adafruit_SSD1306 display(
    Config::SCREEN_WIDTH,
    Config::SCREEN_HEIGHT,
    Config::OLED_MOSI,
    Config::OLED_CLK,
    Config::OLED_DC,
    Config::OLED_RESET,
    Config::OLED_CS);

constexpr uint8_t GAUGE_POINT_COUNT = 9;
constexpr int16_t GAUGE_PIVOT_X = 64;
constexpr int16_t GAUGE_PIVOT_Y = 58;
const int16_t GAUGE_ARC_X[GAUGE_POINT_COUNT] = {22, 30, 40, 52, 64, 76, 88, 98, 106};
const int16_t GAUGE_ARC_Y[GAUGE_POINT_COUNT] = {48, 38, 31, 26, 24, 26, 31, 38, 48};

void gaugeNeedleEndpoint(uint8_t valuePercent, int16_t &xOut, int16_t &yOut)
{
  const uint8_t clamped = (valuePercent > 100) ? 100 : valuePercent;
  const uint16_t scaled = static_cast<uint16_t>(clamped) * static_cast<uint16_t>((GAUGE_POINT_COUNT - 1) * 16U) / 100U;
  const uint8_t segment = scaled / 16U;
  const uint8_t frac = scaled % 16U;

  if (segment >= (GAUGE_POINT_COUNT - 1))
  {
    xOut = GAUGE_ARC_X[GAUGE_POINT_COUNT - 1];
    yOut = GAUGE_ARC_Y[GAUGE_POINT_COUNT - 1];
    return;
  }

  const int16_t x0 = GAUGE_ARC_X[segment];
  const int16_t y0 = GAUGE_ARC_Y[segment];
  const int16_t x1 = GAUGE_ARC_X[segment + 1];
  const int16_t y1 = GAUGE_ARC_Y[segment + 1];

  xOut = x0 + ((x1 - x0) * frac) / 16;
  yOut = y0 + ((y1 - y0) * frac) / 16;
}

// Font metrics of the built-in 5x7 Adafruit font at text size 1.
constexpr int16_t CHAR_W = 6;
constexpr int16_t CHAR_H = 8;
constexpr int16_t HEADER_LINE_Y = 9;

// Format an unsigned fixed-point value (already scaled by 10^decimals)
// into buf, e.g. (738, 2) -> "7.38". Returns text length.
// Avoids Print::printFloat to save flash. buf must hold at least 8 chars.
uint8_t formatFixed(char *buf, uint16_t scaled, uint8_t decimals)
{
  char tmp[8];
  uint8_t n = 0;
  for (uint8_t i = 0; i < decimals; ++i)
  {
    tmp[n++] = static_cast<char>('0' + (scaled % 10U));
    scaled /= 10U;
  }
  if (decimals > 0)
  {
    tmp[n++] = '.';
  }
  do
  {
    tmp[n++] = static_cast<char>('0' + (scaled % 10U));
    scaled /= 10U;
  } while (scaled > 0);

  for (uint8_t i = 0; i < n; ++i)
  {
    buf[i] = tmp[n - 1 - i];
  }
  buf[n] = '\0';
  return n;
}

// Round a non-negative float to an integer, clamped to [0, maxValue].
uint16_t roundClamp(float value, uint16_t maxValue)
{
  if (value <= 0.0f)
  {
    return 0;
  }
  if (value >= static_cast<float>(maxValue))
  {
    return maxValue;
  }
  return static_cast<uint16_t>(value + 0.5f);
}

// Print RAM text so that its last character ends at rightX.
void printRight(const char *text, int16_t rightX, int16_t y)
{
  display.setCursor(rightX - static_cast<int16_t>(strlen(text)) * CHAR_W, y);
  display.print(text);
}

// Print flash text so that its last character ends at rightX.
void printRight(const __FlashStringHelper *text, int16_t rightX, int16_t y)
{
  display.setCursor(rightX - static_cast<int16_t>(strlen_P(reinterpret_cast<const char *>(text))) * CHAR_W, y);
  display.print(text);
}

// Right-aligned unsigned integer.
void printUnsignedRight(uint16_t value, int16_t rightX, int16_t y)
{
  char buf[8];
  formatFixed(buf, value, 0);
  printRight(buf, rightX, y);
}

// Right-aligned voltage in 4 characters: "7.38" below 10 V, "12.6" above.
void printVoltsRight(float volts, int16_t rightX, int16_t y)
{
  char buf[8];
  const uint16_t centiVolts = roundClamp(volts * 100.0f, 9999);
  if (centiVolts >= 1000)
  {
    formatFixed(buf, (centiVolts + 5U) / 10U, 1);
  }
  else
  {
    formatFixed(buf, centiVolts, 2);
  }
  printRight(buf, rightX, y);
}

void printMenuItem(uint8_t item, const Settings &settings, float railVoltageV)
{
  // Print one menu line (label + live value) directly at the current cursor.
  // Avoids snprintf_P/vfprintf to save flash.
  switch (item)
  {
  case MENU_MIN_PULSE:
    display.print(TXT_MENU_MIN_PULSE);
    display.print(settings.minPulseUs);
    break;
  case MENU_CENTER_PULSE:
    display.print(TXT_MENU_CENTER_PULSE);
    display.print(settings.centerPulseUs);
    break;
  case MENU_MAX_PULSE:
    display.print(TXT_MENU_MAX_PULSE);
    display.print(settings.maxPulseUs);
    break;
  case MENU_REVERSE:
    display.print(TXT_MENU_REVERSE);
    display.print(settings.reverse ? TXT_ON : TXT_OFF);
    break;
  case MENU_SWEEP_CYCLE:
    display.print(TXT_MENU_SWEEP_CYCLE);
    display.print(settings.sweepCycleMs / 1000U);
    display.print('.');
    display.print((settings.sweepCycleMs % 1000U) / 100U);
    display.print('s');
    break;
  case MENU_BURN_CYCLES:
    display.print(TXT_MENU_BURN_CYCLES);
    display.print(settings.burnCycles);
    break;
  case MENU_VOLT_CAL:
  {
    // Shows the live rail voltage with the edited calibration applied,
    // so it can be tuned to match a multimeter.
    char buf[8];
    formatFixed(buf, roundClamp(railVoltageV * 100.0f, 9999), 2);
    display.print(TXT_MENU_VOLT_CAL);
    display.print(buf);
    display.print('V');
    break;
  }
  case MENU_WARN_MA:
    display.print(TXT_MENU_WARN_MA);
    display.print(settings.warnmA);
    display.print(F("mA"));
    break;
  case MENU_CRIT_MA:
    display.print(TXT_MENU_CRIT_MA);
    display.print(settings.critmA);
    display.print(F("mA"));
    break;
  case MENU_SAVE_EXIT:
    display.print(TXT_MENU_SAVE_EXIT);
    break;
  case MENU_CANCEL:
    display.print(TXT_MENU_CANCEL);
    break;
  default:
    break;
  }
}

// Format rail voltage as "8.2V" into buf (at least 8 chars); returns text length.
uint8_t formatRailVolts(char *buf, float volts)
{
  uint8_t len = formatFixed(buf, roundClamp(volts * 10.0f, 999), 1);
  buf[len++] = 'V';
  buf[len] = '\0';
  return len;
}

void drawHeader(const __FlashStringHelper *title, bool hvMode, float servoRailVoltageV, const char *modeLabel)
{
  // Single-line header shared by all runtime screens:
  // TITLE   MODE  STD/HV   rail voltage
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(title);

  display.setCursor(48, 0);
  display.print(modeLabel != nullptr ? modeLabel : "---");

  if (hvMode)
  {
    // HV is shown as an inverted badge so it cannot be overlooked.
    display.fillRect(70, 0, 2 * CHAR_W + 3, CHAR_H + 1, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(72, 1);
    display.print(TXT_POWER_HV);
    display.setTextColor(SSD1306_WHITE);
  }
  else
  {
    display.setCursor(72, 0);
    display.print(TXT_POWER_STD);
  }

  char buf[8];
  formatRailVolts(buf, servoRailVoltageV);
  printRight(buf, Config::SCREEN_WIDTH, 0);

  display.drawFastHLine(0, HEADER_LINE_Y, Config::SCREEN_WIDTH, SSD1306_WHITE);
}

void drawSensorMissing()
{
  display.setCursor(0, 24);
  display.print(TXT_INA_NOT_FOUND);
  display.setCursor(0, 36);
  display.print(TXT_CHECK_I2C);
}
} // namespace

namespace DisplayUi
{
bool begin()
{
  // Display object already has pin mapping from config constants.
  return display.begin(SSD1306_SWITCHCAPVCC);
}

void drawBootScreen()
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 24);
  display.println(TXT_BOOT);
  display.display();
}

void drawRailModeNotice(bool hvMode, float servoRailVoltageV)
{
  // Large mode name (size 3, centered), HV on an inverted box; voltage below (size 2).
  display.clearDisplay();
  if (hvMode)
  {
    display.fillRect(34, 2, 60, 34, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }
  display.setTextSize(3);
  display.setCursor(hvMode ? 46 : 37, 8);
  display.print(hvMode ? TXT_POWER_HV : TXT_POWER_STD);

  char buf[8];
  const uint8_t len = formatRailVolts(buf, servoRailVoltageV);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor((Config::SCREEN_WIDTH - static_cast<int16_t>(len) * CHAR_W * 2) / 2, 44);
  display.print(buf);
  display.setTextSize(1);

  display.display();
}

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
    uint16_t burnCycles)
{
  display.clearDisplay();
  drawHeader(TXT_SCREEN_STATUS, hvMode, servoRailVoltageV, modeLabel);

  // Large pulse value is the primary information on this screen.
  display.setTextSize(2);
  display.setCursor(0, 13);
  display.print(currentPulseUs);
  display.setTextSize(1);
  display.setCursor(display.getCursorX() + 2, 20);
  display.print(TXT_US);

  // Position in percent of the configured range, top right.
  char buf[8];
  const uint8_t len = formatFixed(buf, positionPercent, 0);
  buf[len] = '%';
  buf[len + 1] = '\0';
  printRight(buf, Config::SCREEN_WIDTH, 13);
  if (reverse)
  {
    printRight(TXT_REV_MARK, Config::SCREEN_WIDTH, 23);
  }

  // Position bar.
  constexpr int16_t barY = 32;
  constexpr int16_t barH = 8;
  constexpr int16_t barInnerW = Config::SCREEN_WIDTH - 4;
  display.drawRect(0, barY, Config::SCREEN_WIDTH, barH, SSD1306_WHITE);
  const uint8_t clamped = (positionPercent > 100) ? 100 : positionPercent;
  const int16_t fillW = static_cast<int16_t>((static_cast<uint16_t>(barInnerW) * clamped) / 100U);
  if (fillW > 0)
  {
    display.fillRect(2, barY + 2, fillW, barH - 4, SSD1306_WHITE);
  }

  display.setCursor(0, 44);
  display.print(TXT_RANGE);
  display.print(minPulseUs);
  display.print(TXT_DASH);
  display.print(maxPulseUs);

  display.setCursor(0, 55);
  display.print(TXT_REVERSE);
  display.print(reverse ? TXT_ON : TXT_OFF);
  if (showSwpCounter)
  {
    // SWP-only counter: completed cycles, or remaining cycles in burn mode.
    if (burnCycles > 0)
    {
      const uint16_t left = (swpCounter >= burnCycles) ? 0 : static_cast<uint16_t>(burnCycles - swpCounter);
      display.setCursor(64, 55);
      display.print(TXT_LEFT);
      display.print(left);
    }
    else
    {
      display.setCursor(64, 55);
      display.print(TXT_COUNT);
      display.print(swpCounter);
    }
  }

  display.display();
}

void drawGaugeScreen(uint8_t valuePercent, bool hvMode, float servoRailVoltageV, const char *modeLabel)
{
  display.clearDisplay();
  drawHeader(TXT_SCREEN_GAUGE, hvMode, servoRailVoltageV, modeLabel);

  for (uint8_t i = 0; i < (GAUGE_POINT_COUNT - 1); ++i)
  {
    display.drawLine(GAUGE_ARC_X[i], GAUGE_ARC_Y[i], GAUGE_ARC_X[i + 1], GAUGE_ARC_Y[i + 1], SSD1306_WHITE);
  }

  display.setCursor(6, 49);
  display.print(F("0"));
  display.setCursor(108, 49);
  display.print(F("100"));

  // Percent value centered above the arc, clear of the needle.
  char buf[8];
  const uint8_t len = formatFixed(buf, valuePercent, 0);
  buf[len] = '%';
  buf[len + 1] = '\0';
  display.setCursor(GAUGE_PIVOT_X - static_cast<int16_t>(len + 1) * CHAR_W / 2, 13);
  display.print(buf);

  int16_t needleX = GAUGE_ARC_X[0];
  int16_t needleY = GAUGE_ARC_Y[0];
  gaugeNeedleEndpoint(valuePercent, needleX, needleY);
  display.drawLine(GAUGE_PIVOT_X, GAUGE_PIVOT_Y, needleX, needleY, SSD1306_WHITE);
  display.fillCircle(GAUGE_PIVOT_X, GAUGE_PIVOT_Y, 2, SSD1306_WHITE);

  display.display();
}

void drawChannelsScreen(
    bool sensorReady,
    const ChannelReading channels[CHANNEL_COUNT],
    bool hvMode,
    float servoRailVoltageV,
    const char *modeLabel)
{
  display.clearDisplay();
  drawHeader(TXT_SCREEN_CHANNELS, hvMode, servoRailVoltageV, modeLabel);

  if (!sensorReady)
  {
    // Graceful error state if INA3221 is disconnected/miswired.
    drawSensorMissing();
    display.display();
    return;
  }

  // Right edges of the table columns (21 characters per row):
  // "#   mA    V   dV  MAX"
  // "1 1234 7.38 0.12 1640"
  constexpr int16_t colMaRight = 6 * CHAR_W;
  constexpr int16_t colVRight = 11 * CHAR_W;
  constexpr int16_t colDvRight = 16 * CHAR_W;
  constexpr int16_t colMaxRight = 21 * CHAR_W;
  constexpr int16_t headerY = 12;
  constexpr int16_t firstRowY = 24;
  constexpr int16_t rowStepY = 11;

  display.setCursor(0, headerY);
  display.print(F("#"));
  printRight(TXT_COL_MA, colMaRight, headerY);
  printRight(TXT_COL_V, colVRight, headerY);
  printRight(TXT_COL_DV, colDvRight, headerY);
  printRight(TXT_COL_MAX, colMaxRight, headerY);
  display.drawFastHLine(0, headerY + CHAR_H + 1, Config::SCREEN_WIDTH, SSD1306_WHITE);

  for (uint8_t i = 0; i < CHANNEL_COUNT; ++i)
  {
    const ChannelReading &ch = channels[i];
    const int16_t y = firstRowY + static_cast<int16_t>(i) * rowStepY;

    // Critical: whole row inverted. Warning: only the channel number inverted.
    if (ch.crit)
    {
      display.fillRect(0, y - 1, Config::SCREEN_WIDTH, CHAR_H + 1, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    else if (ch.warn)
    {
      display.fillRect(0, y - 1, CHAR_W + 1, CHAR_H + 1, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }

    display.setCursor(1, y);
    display.print(static_cast<char>('1' + i));
    if (!ch.crit)
    {
      display.setTextColor(SSD1306_WHITE);
    }

    printUnsignedRight(roundClamp(ch.currentmA, 9999), colMaRight, y);
    printVoltsRight(ch.busV, colVRight, y);
    printVoltsRight(ch.droopV, colDvRight, y);
    printUnsignedRight(roundClamp(ch.peakmA, 9999), colMaxRight, y);

    display.setTextColor(SSD1306_WHITE);
  }

  display.display();
}

void drawSettingsScreen(uint8_t selectedMenuItem, bool editMode, const Settings &settings, float railVoltageV)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(TXT_SETTINGS);
  if (editMode)
  {
    printRight(TXT_EDIT, Config::SCREEN_WIDTH, 0);
  }

  // Five visible rows, bottom line reserved for control hints.
  constexpr uint8_t visibleRows = 5;
  constexpr uint8_t menuItemCount = static_cast<uint8_t>(MENU_ITEM_COUNT);
  constexpr int16_t rowStartY = 11;
  constexpr int16_t rowStepY = 9;
  constexpr int16_t scrollMarkX = Config::SCREEN_WIDTH - CHAR_W;
  uint8_t firstVisible = 0;

  if (selectedMenuItem >= visibleRows)
  {
    firstVisible = selectedMenuItem - visibleRows + 1;
  }

  for (uint8_t row = 0; row < visibleRows; ++row)
  {
    const uint8_t item = firstVisible + row;
    if (item >= menuItemCount)
    {
      break;
    }

    const int16_t y = rowStartY + (row * rowStepY);
    const bool selected = item == selectedMenuItem;
    if (selected && editMode)
    {
      // Edited item is shown inverted.
      display.fillRect(0, y - 1, scrollMarkX - 1, CHAR_H + 1, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    display.setCursor(0, y);
    display.print(selected ? '>' : ' ');
    printMenuItem(item, settings, railVoltageV);
    display.setTextColor(SSD1306_WHITE);
  }

  // Scroll indicators (CP437 arrow glyphs).
  if (firstVisible > 0)
  {
    display.setCursor(scrollMarkX, rowStartY);
    display.print(static_cast<char>(0x18));
  }
  if (firstVisible + visibleRows < menuItemCount)
  {
    display.setCursor(scrollMarkX, rowStartY + (visibleRows - 1) * rowStepY);
    display.print(static_cast<char>(0x19));
  }

  display.drawFastHLine(0, 55, Config::SCREEN_WIDTH, SSD1306_WHITE);
  display.setCursor(0, 57);
  if (editMode)
  {
    display.print(TXT_HINT_EDIT);
  }
  else
  {
    display.print(TXT_HINT_NAV);
  }

  display.display();
}
} // namespace DisplayUi
