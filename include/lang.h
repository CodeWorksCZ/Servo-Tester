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
#define TXT_FMT_MIN_PULSE PSTR("Min pulz: %u")
#define TXT_FMT_MAX_PULSE PSTR("Max pulz: %u")
#define TXT_FMT_REVERSE PSTR("Reverse: %s")
#define TXT_FMT_SWEEP_CYCLE PSTR("Sweep: %u.%us")
#define TXT_FMT_BURN_CYCLES PSTR("Burn: %u")
#define TXT_FMT_SAVE_EXIT PSTR("Ulozit a zpet")
#define TXT_FMT_CANCEL PSTR("Zrusit")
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
#define TXT_FMT_MIN_PULSE PSTR("Min pulse: %u")
#define TXT_FMT_MAX_PULSE PSTR("Max pulse: %u")
#define TXT_FMT_REVERSE PSTR("Reverse: %s")
#define TXT_FMT_SWEEP_CYCLE PSTR("Sweep cycle: %u.%us")
#define TXT_FMT_BURN_CYCLES PSTR("Burn cycles: %u")
#define TXT_FMT_SAVE_EXIT PSTR("Save & exit")
#define TXT_FMT_CANCEL PSTR("Cancel")
#endif

#endif
