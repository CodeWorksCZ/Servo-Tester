#ifndef LANG_H
#define LANG_H

#include <Arduino.h>
#include <avr/pgmspace.h>

#include "config.h"

// OLED text resources. Keep strings short to fit the 128x64 display and AVR flash.
#if SERVO_TESTER_LANGUAGE == SERVO_TESTER_LANG_CZ
#define TXT_POWER_HV F("HV")
#define TXT_POWER_STD F("STD")
#define TXT_BOOT F("Startuji...")
#define TXT_SCREEN_STATUS F("STAV")
#define TXT_SCREEN_GAUGE F("UKAZ")
#define TXT_SCREEN_CHANNELS F("KANALY")
#define TXT_COL_MA F("mA")
#define TXT_COL_V F("V")
#define TXT_COL_DV F("dV")
#define TXT_COL_MAX F("MAX")
#define TXT_REV_MARK F("REV")
#define TXT_US F("us")
#define TXT_RANGE F("Rozsah:")
#define TXT_DASH F("-")
#define TXT_REVERSE F("Rev:")
#define TXT_ON "ZAP"
#define TXT_OFF "VYP"
#define TXT_LEFT F("L:")
#define TXT_COUNT F("Cnt:")
#define TXT_PERCENT F("%")
#define TXT_INA_NOT_FOUND F("INA3221 nenalezen")
#define TXT_CHECK_I2C F("Zkontroluj I2C")
#define TXT_SETTINGS F("Nastaveni")
#define TXT_EDIT F("EDIT")
#define TXT_HINT_EDIT F("U/D:Hod SEL:OK")
#define TXT_HINT_NAV F("U/D:Pol SEL:OK")
#define TXT_MENU_MIN_PULSE F("Min pulz: ")
#define TXT_MENU_CENTER_PULSE F("Stred: ")
#define TXT_MENU_MAX_PULSE F("Max pulz: ")
#define TXT_MENU_REVERSE F("Reverse: ")
#define TXT_MENU_SWEEP_CYCLE F("Sweep: ")
#define TXT_MENU_BURN_CYCLES F("Burn: ")
#define TXT_MENU_VOLT_CAL F("Kalib. U: ")
#define TXT_MENU_WARN_MA F("Varovani: ")
#define TXT_MENU_CRIT_MA F("Kriticky: ")
#define TXT_MENU_SAVE_EXIT F("Ulozit a zpet")
#define TXT_MENU_CANCEL F("Zrusit")
#else
#define TXT_POWER_HV F("HV")
#define TXT_POWER_STD F("STD")
#define TXT_BOOT F("Starting...")
#define TXT_SCREEN_STATUS F("STATUS")
#define TXT_SCREEN_GAUGE F("GAUGE")
#define TXT_SCREEN_CHANNELS F("CHAN")
#define TXT_COL_MA F("mA")
#define TXT_COL_V F("V")
#define TXT_COL_DV F("dV")
#define TXT_COL_MAX F("MAX")
#define TXT_REV_MARK F("REV")
#define TXT_US F("us")
#define TXT_RANGE F("Range:")
#define TXT_DASH F("-")
#define TXT_REVERSE F("Rev:")
#define TXT_ON "ON"
#define TXT_OFF "OFF"
#define TXT_LEFT F("L:")
#define TXT_COUNT F("Cnt:")
#define TXT_PERCENT F("%")
#define TXT_INA_NOT_FOUND F("INA3221 not found")
#define TXT_CHECK_I2C F("Check I2C wiring")
#define TXT_SETTINGS F("Settings")
#define TXT_EDIT F("EDIT")
#define TXT_HINT_EDIT F("U/D:Val SEL:Done")
#define TXT_HINT_NAV F("U/D:Item SEL:OK")
#define TXT_MENU_MIN_PULSE F("Min pulse: ")
#define TXT_MENU_CENTER_PULSE F("Center: ")
#define TXT_MENU_MAX_PULSE F("Max pulse: ")
#define TXT_MENU_REVERSE F("Reverse: ")
#define TXT_MENU_SWEEP_CYCLE F("Sweep cycle: ")
#define TXT_MENU_BURN_CYCLES F("Burn cycles: ")
#define TXT_MENU_VOLT_CAL F("Volt cal: ")
#define TXT_MENU_WARN_MA F("Warn: ")
#define TXT_MENU_CRIT_MA F("Crit: ")
#define TXT_MENU_SAVE_EXIT F("Save & exit")
#define TXT_MENU_CANCEL F("Cancel")
#endif

#endif
