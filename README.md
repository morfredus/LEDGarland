# LEDGarland

**Version 5.10.0** · ESP32 firmware (PlatformIO / Arduino) · [Version française](README_FR.md)

Controller for a **2-wire bi-directional LED garland** (TB6612FNG driver) and an **8x8 NeoPixel matrix**, with a web dashboard, OTA updates, motion-triggered modes and an optional OLED screen.

| | |
|---|---|
| **Boards** | ESP32 Classic (DevKitC / IdeaSpark), ESP32 Wroom (DevKit V1), ESP32-S3 Mini, ESP32-S3 Super Mini |
| **Garland** | 9 effects + Off + Auto, 8-bit PWM at 5 kHz |
| **Matrix** | 39 built-in animations in 4 themes (Christmas, Party, Easter, Modern), played all together or by theme; **web editor for your own animations** (pixel by pixel, colours, frames, save/edit/delete); brightness 0-255 |
| **Control** | Web dashboard, 2 physical buttons, mDNS name (`garland.local` by default) |
| **Sensors** | PIR HC-SR501 or RCWL-0516 radar, auto-detected |
| **Persistence** | Settings saved in NVS and restored at boot |

## Contents

1. [Quick start](#quick-start)
2. [Using the garland](#using-the-garland)
3. [Configuration](#configuration)
4. [Project layout](#project-layout)
5. [Development](#development)
6. [Documentation](#documentation)

## Quick start

1. **Install** [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. **Wi-Fi**: copy `include/secrets_example.h` to `include/secrets.h` and list your networks (the file is git-ignored; the strongest known network is used).
3. **Wire** the components: see [docs/PIN_MAPPING.md](docs/PIN_MAPPING.md) and [docs/HARDWARE_GUIDE.md](docs/HARDWARE_GUIDE.md). Decoupling of the matrix supply: [docs/POWER_DECOUPLING.md](docs/POWER_DECOUPLING.md).
4. **Build and flash** the environment matching your board:

   | Board | Environment |
   |---|---|
   | ESP32 Classic (DevKitC) | `esp32devkitc` |
   | ESP32 Wroom (DevKit V1) | `esp32wroom` |
   | ESP32-S3 Mini / Super Mini | `esp32s3_supermini` (default; `esp32s3_mini` is an alias) |

   ```bash
   pio run -e esp32s3_supermini -t upload
   pio device monitor
   ```
5. **Open** `http://garland.local` (or the IP shown on the OLED / serial monitor).

> **Custom board definitions**: `boards/` holds the S3 definitions and `platformio.ini` points to it with `boards_dir`. If you set the `PLATFORMIO_BOARDS_DIR` environment variable, it overrides that setting: copy the JSON files into the folder it names.

## Using the garland

### Physical controls

| Control | Action |
|---|---|
| **User button**, 1 click | Next garland animation |
| **User button**, 2 clicks | Next matrix animation |
| **User button**, long press | Next operating mode |
| **BOOT button**, long press (1 s) | Reboot |

### Operating modes

| Mode | Garland | Matrix |
|---|---|---|
| **Permanent** | always on | always on |
| **Motion trigger** | on after motion, for the configured duration | follows the garland |
| **Motion (garland only)** | on after motion | always on |

At power-up a 10-second intro animation plays, then the saved mode and animation are applied. In **Auto** animation mode the garland and the matrix each cycle through their animations at their own interval (5 s to 5 min).

### OLED screen

Optional SSD1306 128x64 (or 128x32, see `OLED_HEIGHT`). Three modes, switchable from the web UI and saved: **Animated** (status + decorative animation), **Static**, **Off**. It shows the Wi-Fi network, IP, `.local` name, mode and current animations.

### Web dashboard

Open the device address in a browser: system information, garland and matrix controls (instant save, no "Apply" buttons), intervals, matrix brightness, display mode, device name (mDNS) and firmware update. The JSON state is available at `/status`; the full route list is in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#web-api).

### Firmware updates over the air

- **Browser**: `http://garland.local/update`, then select `firmware.bin`.
- **PlatformIO**: `pio run -e <env> -t upload --upload-port <device IP>`.

See [docs/OTA_UPDATE.md](docs/OTA_UPDATE.md).

> **Security**: the web interface and both OTA paths have **no authentication**. Run the device on a trusted private network only. State-changing routes (`/reboot`, `/save`, `/load`, `/erase`) require `POST`.

## morfSystem

LEDGarland announces itself on the local network to the [morfSystem](https://github.com/morfredus) fleet: a short UDP heartbeat (`morfbeacon/1`, port 45454, every 15 s) declaring the `web_ui` capability, so a monitor can list the device and link to its interface. Details are read on demand from `GET /status` (version, state, free heap, offered API) and `GET /healthz` answers 200 when the device is alive.

The device stays fully autonomous: with no receiver on the network nothing changes, and `-D MORF_ECOSYSTEM_ENABLED=0` turns the announcement off (e.g. on a test bench). The emitter is a vendored, unmodified copy in `third_party/morf/beacon-arduino/` (see its README).

## Configuration

| What | Where |
|---|---|
| Wi-Fi networks | `include/secrets.h` |
| Default device name, animation intervals, OLED size/rotation, default display mode | `include/config.h` |
| Pin mapping per board | `include/board_config.h` |
| Serial debug logs | `-D ENABLE_DEBUG_LOG` in `platformio.ini` (remove for a quiet build) |
| morfSystem announcement | `MORF_ECOSYSTEM_ENABLED` in `config.h` (1 by default) |
| Project version | `PROJECT_VERSION` in `platformio.ini` (single source) |

Everything changed at runtime (mode, animations, intervals, brightness, device name, display mode) is stored in flash (NVS) and restored at boot. `/erase` wipes it.

## Project layout

```
include/          Public headers (one per module) + board_config.h, config.h
src/
  main.cpp                    Assembles the modules: setup(), loop(), buttons
  garland_control.cpp         Garland animations, modes, motion sensor
  matrix8x8_control.cpp       Matrix state, auto mode, persistence
  matrix8x8_animations.cpp    One render function per matrix animation
  matrix8x8_internal.h        Private interface between the two matrix files
  matrix_custom.cpp           Custom animations: LittleFS storage, validation, playback
  morf_presence.cpp           morfSystem: morfBeacon heartbeat, /status document
  device_settings.cpp         Device name and display mode (NVS)
  network_manager.cpp         Wi-Fi (multi-network), mDNS, ArduinoOTA
  web_interface.cpp           HTTP routes and web OTA
  web_pages.cpp               HTML generation
  display_oled.cpp            OLED driver (U8g2)
  display_presenter.cpp       Builds the status shown on the OLED
include/nvs_store.h           RAII wrapper over the NVS API
boards/                       Custom PlatformIO board definitions
docs/                         Guides (EN + FR)
```

Module responsibilities and data flow: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Development

```bash
pio run                      # build the default environment
pio run -e esp32wroom        # build another one
```

A GitHub Action builds every environment on each push. Conventions:

- Standard C++17: `constexpr` instead of `#define` for constants, anonymous namespaces / `static` for file-private code, `nullptr`, RAII (`NvsStore`).
- One module = one header + one source file with a single responsibility; modules talk through their headers only.
- Never block in `loop()`: use `millis()` timers.
- Doxygen-style comments (`/** ... */`) on every public function.

Adding a matrix animation: see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#adding-an-animation).

## Documentation

[User guide](docs/USER_GUIDE.md) · [Matrix animations & editor](docs/MATRIX_ANIMATIONS.md) · [Architecture](docs/ARCHITECTURE.md) · [Pin mapping](docs/PIN_MAPPING.md) · [Hardware](docs/HARDWARE_GUIDE.md) · [PIR sensor](docs/PIR_SENSOR_SETUP.md) · [Radar sensor](docs/RADAR_SENSOR_SETUP.md) · [OTA](docs/OTA_UPDATE.md) · [Troubleshooting](docs/TROUBLESHOOTING.md) · [Changelog](CHANGELOG.md)

Each guide also exists in French (`*_FR.md`).

## License

Provided as-is for educational and personal use. Thanks to PlatformIO, Adafruit (NeoPixel) and the U8g2 / ArduinoJson / OneButton authors.
