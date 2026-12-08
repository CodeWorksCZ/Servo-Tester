# Servo Tester – User Manual

RC servo tester based on the Arduino Pro Mini (ATmega328P, 16 MHz) with an OLED
display, three control modes, and current / voltage monitoring of up to three
servo channels through an INA3221.

![Servo Tester render](hardware/Images/Render.png)

## Contents

1. [Features](#1-features)
2. [Specifications](#2-specifications)
3. [Wiring](#3-wiring)
4. [Power](#4-power)
5. [Quick Start](#5-quick-start)
6. [Controls](#6-controls)
7. [Control Modes](#7-control-modes)
8. [OLED Screens](#8-oled-screens)
9. [Settings Menu](#9-settings-menu)
10. [Current Alerts (WR / CR)](#10-current-alerts-wr--cr)
11. [STD / HV Detection and Voltage Calibration](#11-std--hv-detection-and-voltage-calibration)
12. [LEDs](#12-leds)
13. [Build and Upload](#13-build-and-upload)
14. [Configuration Reference](#14-configuration-reference)
15. [Language Selection](#15-language-selection)
16. [Troubleshooting](#16-troubleshooting)

---

## 1. Features

- Three control modes: `POT` (potentiometer), `CENTER`, `SWEEP`
- `SWEEP` with adjustable cycle time and optional burn-in cycle count
- Filtered potentiometer input, so the servo stays still when the knob is not moved
- OLED screens: `STATUS`, `GAUGE`, `CHAN`
- Current, bus voltage, voltage droop and peak current on 3 INA3221 channels
- Warning / critical current alerts per channel, with an optional alert LED
- Automatic `STD` / `HV` servo rail detection with indicator LEDs
- Settings stored in EEPROM
- English or Czech UI, selected at compile time

## 2. Specifications

| Parameter | Value |
| --- | --- |
| MCU | ATmega328P, 16 MHz (Arduino Pro Mini) |
| Display | SSD1306 OLED 128×64, software SPI |
| Servo pulse range | 500–2500 µs (adjustable min/max, minimum span 100 µs) |
| Servo frame rate | 50 Hz (Arduino `Servo` library) |
| Sweep cycle | 0.5–10.0 s per full min → max → min cycle |
| Burn-in cycles | 0 (infinite) to 9999 |
| Current measurement | 3 channels, 0.1 Ω shunts, up to approx. 1.64 A per channel |
| INA3221 refresh | 200 ms |
| Rail voltage sensing | ADC on `A1`, 47k / 22k divider, up to approx. 15 V |
| Logic supply | 5 V |

## 3. Wiring

The full pin list is in [`pins.txt`](pins.txt).

| Pin | Function |
| --- | --- |
| `D2` | `UP` button (to GND) |
| `D3` | `DOWN` button (to GND) |
| `D4` | Alert LED (optional) |
| `D5` | `SELECT` button (to GND) |
| `D6` | Servo signal |
| `D7` | STD rail LED (optional) |
| `D8` | HV rail LED (optional) |
| `D9` | OLED `CLK` / `D0` |
| `D10` | OLED `MOSI` / `DIN` / `D1` |
| `D11` | OLED `RST` |
| `D12` | OLED `DC` |
| `D13` | OLED `CS` |
| `A0` | Potentiometer wiper |
| `A1` | Servo rail voltage divider |
| `A4` | INA3221 `SDA` |
| `A5` | INA3221 `SCL` |

Buttons use the internal pull-ups and are active low (button connects the pin
to GND).

Minimum for operation: Arduino with firmware, OLED, `SELECT` button (ideally
also `UP` and `DOWN`), servo signal on `D6`, and a common ground between the
Arduino and the servo supply. The INA3221 and all LEDs are optional.

## 4. Power

- Logic (Arduino, OLED, INA3221): stable 5 V.
- Servo rail: according to the servo type (`STD` approx. 4.8–6 V, `HV` up to 8.4 V).
- Always connect the logic ground and the servo supply ground together.

Recommended on the servo rail:

- bulk capacitor 470–1000 µF
- 100 nF ceramic capacitor near each servo connector

> **Note:** The rail voltage is measured relative to the 5 V logic supply, so
> an unstable 5 V supply also makes the displayed rail voltage less accurate.

## 5. Quick Start

1. Connect the servo and the servo power supply.
2. Power on the tester. All LEDs light up for 0.5 s (self-test), then the
   `STATUS` screen appears.
3. The tester starts in `POT` mode. Turn the potentiometer to move the servo.
4. Press `UP` / `DOWN` to switch between `POT`, `CENTER` and `SWEEP`.
5. Short-press `SELECT` to cycle through the screens.
6. Hold `SELECT` to open the settings (pulse range, reverse, sweep time,
   burn-in cycles).

## 6. Controls

### Status screens

| Action | Result |
| --- | --- |
| `SELECT` short press | Next screen (`STATUS` → `GAUGE` → `CHAN` → `STATUS`) |
| `SELECT` hold (0.7 s) | Open the settings menu |
| `UP` | Next control mode |
| `DOWN` | Previous control mode |
| `DOWN` hold (0.7 s) on `CHAN` | Reset `MAX` and `dV` |

On the `CHAN` screen a short tap of `DOWN` changes the mode when the button is
**released**, so that holding `DOWN` for a reset does not change the mode.

### Settings menu

| Action | Navigating | Editing a value |
| --- | --- | --- |
| `UP` / `DOWN` | Move the cursor | Change the value |
| `UP` / `DOWN` hold | Repeats every 100 ms after 0.4 s | Repeats; after approx. 1.4 s, 10× larger steps |
| `SELECT` | Edit the item / run `Save & exit` / `Cancel` | Finish editing |
| `SELECT` hold (0.7 s) | Save and exit | Save and exit |

## 7. Control Modes

The active mode is shown in the header as `POT`, `CEN` or `SWP`.

### POT

The servo follows the potentiometer across the configured `Min pulse` –
`Max pulse` range. The knob midpoint always gives the `Center` pulse: the
lower half of the knob covers `Min pulse` – `Center`, the upper half
`Center` – `Max pulse`. The input is filtered (4× oversampling, smoothing and a
small hysteresis), so the servo does not twitch from ADC noise. The end stops
are always reached exactly. `Reverse` inverts the knob direction.

### CENTER

The servo is held at the configured `Center` pulse (default 1500 µs), even
if the `Min pulse` / `Max pulse` range is not symmetric. Useful for centering
servo horns.

### SWEEP

The servo moves continuously min → max → min. One cycle takes the configured
`Sweep cycle` time. The timing follows the real clock, so the cycle time stays
accurate even while the display is being redrawn.

- `Burn cycles` = `0`: runs until the mode is changed; the `STATUS` screen
  shows completed cycles as `Cnt`.
- `Burn cycles` > `0`: the `STATUS` screen shows the remaining cycles as `L`.
  After the last cycle the servo stops at the center position.

The counter restarts when you enter `SWEEP` mode or save the settings.

## 8. OLED Screens

All status screens share a one-line header:

```text
STATUS  POT STD   5.0V
```

| Field | Meaning |
| --- | --- |
| `STATUS` | Screen title |
| `POT` | Control mode (`POT`, `CEN`, `SWP`) |
| `STD` | Detected rail mode (`STD` or `HV`) |
| `5.0V` | Measured servo rail voltage |

`HV` is shown inverted (white box), so it stands out from `STD`. Whenever the
rail mode changes, a full-screen notice with the new mode and the rail voltage
is shown for 1.5 s (`RAIL_MODE_NOTICE_MS` in `include/config.h`, `0` turns it off).

### 8.1 STATUS

```text
STATUS  POT STD   5.0V
----------------------
1500 us            50%
                   REV
[#########           ]
Range:1000-2000
Rev:OFF     Cnt:12
```

- **Large number**: current servo pulse in µs.
- **`%`** and **bar**: position within the configured range (0 % = `Min pulse`,
  100 % = `Max pulse`).
- **`REV`**: shown when `Reverse` is enabled.
- **`Range`**: configured pulse range.
- **`Cnt` / `L`**: in `SWEEP` only, completed or remaining cycles.

### 8.2 GAUGE

```text
GAUGE   POT STD   5.0V
----------------------
          50%
        .------.
   0   /        \   100
            |
            o
```

Needle gauge of the servo position, 0–100 % of the configured range. The
displayed value is smoothed so that the needle does not flicker.

### 8.3 CHAN

```text
CHAN    POT STD   5.0V
----------------------
#   mA    V   dV  MAX
----------------------
1  125 6.05 0.03  420
2    0 0.00 0.00    0
3 1250 5.91 0.17 1300
```

| Column | Meaning |
| --- | --- |
| `#` | INA3221 channel |
| `mA` | Live current |
| `V` | Bus voltage (`7.38` below 10 V, `12.6` above) |
| `dV` | Voltage droop from the highest voltage seen since startup or reset |
| `MAX` | Peak current since startup or reset |

- **Warning** (`WR`): the channel number is shown inverted.
- **Critical** (`CR`): the whole row is shown inverted.

**Reset:** hold `DOWN` for 0.7 s to reset `MAX` and `dV`. The droop reference
restarts from the present voltage, so reset it while the servo is idle.

`dV` shows how much the supply sags under load; `MAX` catches short current
spikes during fast moves or stall tests.

If no INA3221 is detected, the screen shows `INA3221 not found` / `Check I2C wiring`.

## 9. Settings Menu

Hold `SELECT` to open the menu. Five items are visible at a time; arrows on
the right show that the list continues. The edited item is shown inverted.
Hold `SELECT` again anywhere in the menu to save and exit.

**Live preview:** while you edit `Min pulse`, `Center` or `Max pulse`, the
servo moves to the value being edited. You can find the end stops and the
neutral position by watching the servo. When you leave the item, the servo
returns to the active control mode.

| Item | Range | Step (fast) | Default |
| --- | --- | --- | --- |
| `Min pulse` | 500 µs up to `Max pulse` − 100 µs | 10 µs (100 µs) | 1000 µs |
| `Center` | `Min pulse` up to `Max pulse` | 10 µs (100 µs) | 1500 µs |
| `Max pulse` | `Min pulse` + 100 µs up to 2500 µs | 10 µs (100 µs) | 2000 µs |
| `Reverse` | `ON` / `OFF` (any button toggles), `POT` mode only | – | `OFF` |
| `Sweep cycle` | 0.5–10.0 s | 0.5 s | 3.0 s |
| `Burn cycles` | 0–9999 (`0` = infinite) | 10 (100) | 0 |
| `Volt cal` | Shows the live rail voltage; adjust it to match a multimeter (factor 0.500–1.500) | 0.1 % (1 %) | factor 0.958 |
| `Warn` | 10 mA up to `Crit` | 10 mA (100 mA) | 900 mA |
| `Crit` | `Warn` up to 5000 mA | 10 mA (100 mA) | 1300 mA |
| `Save & exit` | Saves to EEPROM and returns | – | – |
| `Cancel` | Discards changes and returns | – | – |

If `Min pulse` or `Max pulse` moves past `Center`, `Center` moves with it.
In the same way, `Warn` never exceeds `Crit`.

Settings are stored in EEPROM and survive power-off. If the stored data is
invalid or from an older firmware version, the defaults are restored
automatically. Firmware v1.1 adds `Center`, `Volt cal`, `Warn` and `Crit`,
so settings saved by v1.0 are reset to defaults once.

> **Tip:** Before testing an unknown servo, narrow the range (for example
> 1100–1900 µs). Then edit `Min pulse` / `Max pulse` with the live preview and
> widen the range gradually until the servo just stops moving, so it is not
> driven into its mechanical end stops.

## 10. Current Alerts (WR / CR)

All INA3221 channels share two thresholds, set in the settings menu
(`Warn`, `Crit`). Defaults:

| Level | Threshold | Display |
| --- | --- | --- |
| Warning (`WR`) | 900 mA | Channel number inverted |
| Critical (`CR`) | 1300 mA | Whole row inverted |

- Channels with a bus voltage below 0.5 V (not connected) never raise an alert.
- While any channel is in `WR` or `CR`, the alert LED on `D4` is on.
- With the default 0.1 Ω shunts the measurement saturates at approx. 1.64 A,
  so keep the thresholds below that value.

The default values are `INA3221_WARN_MA_DEFAULT` and `INA3221_CRIT_MA_DEFAULT`
in `include/config.h`.

## 11. STD / HV Detection and Voltage Calibration

The servo rail voltage is measured on `A1` through a resistor divider and shown
in the header.

- Rail at or above **6.6 V** → `HV`
- Rail below **6.2 V** → `STD` (0.4 V hysteresis prevents flicker)

The threshold lies between a typical STD rail (4.8–6.0 V) and a typical HV rail
(7.4–8.4 V). If your rails differ, adjust `SERVO_VSENSE_HV_THRESHOLD_V` and
`SERVO_VSENSE_HV_HYSTERESIS_V` in `include/config.h`. After switching from HV to
STD, a large capacitor on the rail can keep the voltage high for a while; the
mode changes once the voltage drops below 6.2 V.

Instead of automatic detection you can use a physical STD/HV switch: set
`MODE_SWITCH_PIN` in `include/config.h`. The voltage is still displayed.

### Calibration

Calibration is done in the settings menu, no rebuild is needed:

1. Power the servo rail and measure it with a multimeter.
2. Hold `SELECT` to open the settings, select `Volt cal` and press `SELECT`.
3. The item shows the live rail voltage. Press `UP` / `DOWN` until it matches
   the multimeter (one step = 0.1 %, about 5 mV at 5 V).
4. Hold `SELECT` to save.

The calibration factor is stored in EEPROM. Its default is
`SERVO_VSENSE_CAL_DEFAULT_PERMILLE` in `include/config.h` (958 = 0.958).
If you change the divider resistors, also update `SERVO_VSENSE_R1_OHMS` and
`SERVO_VSENSE_R2_OHMS`.

## 12. LEDs

| LED | Pin | On when |
| --- | --- | --- |
| Alert | `D4` | Any channel in `WR` or `CR` |
| STD | `D7` | Rail detected as `STD` |
| HV | `D8` | Rail detected as `HV` |

All LEDs light up for 0.5 s at power-on as a self-test. Each LED can be
disabled (pin set to `255`) or its polarity changed in `include/config.h`.

## 13. Build and Upload

The firmware is a [PlatformIO](https://platformio.org/) project.

1. Install PlatformIO (VS Code extension or CLI).
2. Connect a USB-serial adapter (FTDI / CH340) to the Pro Mini programming header.
3. Optionally set `upload_port` in `platformio.ini` (for example `COM5`).
4. Build and upload:

```bash
pio run -e pro16MHzatmega328              # build
pio run -e pro16MHzatmega328 -t upload    # build and upload
```

On Windows without `pio` in `PATH`:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e pro16MHzatmega328 -t upload
```

> **Note:** Flash usage is approx. 92 % of 30 KB. Check the size
> report after adding features.

## 14. Configuration Reference

All compile-time options are in [`include/config.h`](include/config.h).

| Group | Main options |
| --- | --- |
| Pins | `SERVO_PIN`, `POT_PIN`, `BTN_*_PIN`, `OLED_*`, LED pins |
| Pulse limits | `PULSE_MIN_LIMIT`, `PULSE_MAX_LIMIT`, `PULSE_DEFAULT_MIN/MAX`, `PULSE_STEP_US`, `MIN_PULSE_SPAN_US` |
| Sweep | `SWEEP_CYCLE_MIN/MAX/DEFAULT/STEP_MS`, `BURN_CYCLES_*` |
| Potentiometer filter | `POT_OVERSAMPLE`, `POT_FILTER_SHIFT`, `POT_HYSTERESIS` |
| Buttons | `BUTTON_DEBOUNCE_MS`, `BUTTON_LONG_PRESS_MS`, `BUTTON_REPEAT_*`, `BUTTON_ACTIVE_LOW` |
| Rail voltage | `SERVO_VSENSE_R1/R2_OHMS`, `SERVO_VSENSE_CAL_DEFAULT_PERMILLE`, `SERVO_VSENSE_HV_THRESHOLD_V`, `SERVO_VSENSE_HV_HYSTERESIS_V` |
| STD/HV switch | `MODE_SWITCH_PIN`, `MODE_SWITCH_ACTIVE_LOW`, `MODE_SWITCH_USE_PULLUP` |
| INA3221 | `INA3221_I2C_ADDRESS`, `INA3221_SHUNT_OHMS_CH*`, `INA3221_CAL_FACTOR_CH*`, `INA3221_WARN_MA_DEFAULT`, `INA3221_CRIT_MA_DEFAULT` |
| LEDs | `ALERT_LED_*`, `POWER_MODE_LED_ACTIVE_HIGH`, `LED_STARTUP_TEST_MS` |
| Display | `UI_REFRESH_MS`, `GAUGE_DEADBAND_PERCENT`, `GAUGE_MAX_STEP_PERCENT` |
| Debug | `SERIAL_DEBUG_ENABLED`, `SERIAL_DEBUG_BAUD` |

> When you change the layout of the stored settings, increase
> `SETTINGS_VERSION` so that old EEPROM data is replaced by defaults.

## 15. Language Selection

The UI language is selected at compile time in `include/config.h`:

```cpp
#define SERVO_TESTER_LANGUAGE SERVO_TESTER_LANG_EN   // or SERVO_TESTER_LANG_CZ
```

Only the selected language is compiled in, to save flash. Texts are in
[`include/lang.h`](include/lang.h). In Czech, the screen titles are `STAV`,
`UKAZ` and `KANALY`.

## 16. Troubleshooting

| Problem | Cause / solution |
| --- | --- |
| Display stays dark | Check the OLED wiring (`D9`–`D13`) and its supply. |
| `INA3221 not found` | Check `SDA` / `SCL` on `A4` / `A5`, the INA3221 supply and the I2C address (`0x40`). |
| Servo does not move | Check the common ground, the servo supply and the signal on `D6`. |
| Servo hits its end stops | Narrow `Min pulse` / `Max pulse` in the settings. |
| Rail voltage reading is wrong | Calibrate it with `Volt cal` in the settings; check the divider values. |
| `STD` / `HV` is wrong or flickers | The rail is near the 6.6 V threshold; adjust `SERVO_VSENSE_HV_THRESHOLD_V` or the hysteresis, and check the voltage calibration. |
| Current stops at approx. 1640 mA | Shunt limit; use smaller shunts (for example 0.05 Ω) and update `INA3221_SHUNT_OHMS_CH*`. |
| `MAX` / `dV` values are old | Hold `DOWN` on the `CHAN` screen to reset them. |
| Settings are lost after a firmware update | `SETTINGS_VERSION` changed; this is intentional, set them again. |

### Serial check

If `SERIAL_DEBUG_ENABLED` is `true`, the tester prints one line at
115200 baud after boot:

- `INA3221 OK`
- `INA3221 NOT FOUND`
