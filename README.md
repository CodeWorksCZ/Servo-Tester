# Servo Tester

RC servo tester based on the Arduino Pro Mini (ATmega328P, 16 MHz). It drives a
servo by potentiometer, at a fixed center or in an automatic sweep, and measures
current and voltage on up to three servo channels with an INA3221.

![Servo Tester render](hardware/Images/Render.png)

📖 **[User manual](MANUAL.md)** – wiring, controls, screens, settings and troubleshooting.

## Download

Prebuilt firmware is attached to each [release](https://github.com/CodeWorksCZ/Servo-Tester/releases/latest):

- `firmware.hex` – English UI
- `firmware-cz.hex` – Czech UI

Flash it with a USB-serial adapter:

```bash
avrdude -p atmega328p -c arduino -P COM5 -b 57600 -U flash:w:firmware.hex:i
```

Replace `COM5` with your port (`/dev/ttyUSB0` on Linux).

## Features

- **Control modes:** `POT` (potentiometer), `CENTER`, `SWEEP` with adjustable cycle time and burn-in cycle count
- **Smooth control:** filtered potentiometer input and accurate sweep timing
- **OLED screens:**
  - `STATUS`: large pulse value and position bar
  - `GAUGE`: needle gauge
  - `CHAN`: current, bus voltage, droop and peak current for all three channels
- **Current alerts:** warning and critical thresholds, shown as inverted rows and on an alert LED
- **STD / HV detection:** automatic detection of the servo supply, HV shown as an inverted badge, full-screen notice when the mode changes, indicator LEDs
- **Settings on the device:**
  - pulse range and center, with live preview on the servo
  - reverse
  - sweep time and burn-in cycles
  - voltage calibration
  - current thresholds
- **Settings storage:** all settings are kept in EEPROM
- **UI language:** English or Czech, selected at compile time

## Controls

| Button | Status screens | Settings menu |
| --- | --- | --- |
| `SELECT` short | Next screen | Edit item / confirm |
| `SELECT` hold | Open settings | Save and exit |
| `UP` / `DOWN` | Change control mode | Move cursor / change value (hold to repeat) |
| `DOWN` hold on `CHAN` | Reset peak current and droop | – |

See the [manual](MANUAL.md#6-controls) for details.

## Hardware

| Part | Notes |
| --- | --- |
| Arduino Pro Mini | ATmega328P, 16 MHz, 5 V |
| SSD1306 OLED 128×64 | Software SPI on `D9`–`D13` |
| INA3221 | 3 channels, 0.1 Ω shunts, I2C on `A4` / `A5` |
| Buttons | `UP` `D2`, `DOWN` `D3`, `SELECT` `D5` (to GND) |
| Potentiometer | `A0` |
| Servo signal | `D6` |
| Rail voltage divider | `A1` |
| LEDs | Alert `D4`, STD `D7`, HV `D8` |

The full pin list is in [`pins.txt`](pins.txt). The hardware files are in [`hardware/`](hardware/):

- KiCad project
- schematic PDF
- BOM
- 3D model
- enclosure

## Building from Source

The firmware is a [PlatformIO](https://platformio.org/) project (environment `pro16MHzatmega328`).

```bash
pio run -e pro16MHzatmega328              # build
pio run -e pro16MHzatmega328 -t upload    # build and upload
```

All compile-time options are in [`include/config.h`](include/config.h). Among others:

- pins
- pulse limits
- timing
- filters
- STD/HV threshold
- defaults for calibration and thresholds
- UI language (`SERVO_TESTER_LANGUAGE`)

See the [configuration reference](MANUAL.md#14-configuration-reference).

Libraries:

- Adafruit SSD1306
- Adafruit GFX
- Adafruit INA3221
- Servo

## Project Layout

| Path | Contents |
| --- | --- |
| `src/main.cpp` | Entry point (`setup` / `loop`) |
| `src/app_controller.*` | Application state machine, servo output, menu logic |
| `src/display_ui.*` | OLED screens |
| `src/ina_monitor.*` | INA3221 readings, peaks and alerts |
| `src/button_input.*` | Debounce, long press and auto-repeat |
| `src/settings_store.*` | EEPROM load / save / validation |
| `src/app_types.h` | Shared structs and enums |
| `include/config.h` | Compile-time configuration |
| `include/lang.h` | UI texts (English / Czech) |
| `hardware/` | KiCad, schematics, BOM, datasheets, 3D model, enclosure |

## License

[MIT](LICENSE)
