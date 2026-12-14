# Architecture (v5.10.0)

## Principles

- **One module, one responsibility.** Each module has a header (public API, Doxygen comments) and a source file; modules interact only through headers.
- **No blocking code in `loop()`.** Everything is paced with `millis()`. The only `delay()` calls are at boot and just before a reboot.
- **Standard C++17.** `constexpr` constants, anonymous namespaces for file-private code, RAII for resources (`NvsStore`), tables instead of repeated `switch` statements.
- **Single sources of truth.** Version in `platformio.ini`; defaults in `config.h`; pins in `board_config.h`.

## Modules

```
                         main.cpp  (setup / loop / buttons)
     ┌──────────────┬───────────┴───────────┬─────────────────┐
garland_control  matrix8x8_control   network_manager   display_presenter
                    │   └ matrix8x8_animations    │         │
                    │                       web_interface   display_oled
                    └──────────┬───────────────────┘
               device_settings · nvs_store · config · board_config
```

| Module | Responsibility | Depends on |
|---|---|---|
| `main.cpp` | Initialises modules in order, polls buttons, calls `update*()` and `networkLoop()`, refreshes the OLED | all public headers |
| `garland_control` | Garland animations (TB6612FNG, PWM), operating modes, intro animation, motion sensor (PIR/RCWL auto-detection), garland settings in NVS | `board_config`, `nvs_store` |
| `matrix8x8_control` | Matrix state, Auto mode, brightness, scheduling (one frame every 15 ms), matrix settings in NVS, public API | `garland_control` (mode), `nvs_store` |
| `matrix8x8_animations` | One `animateXxx()` render function per animation, and the 8x8 bitmaps | `matrix8x8_internal.h` (private) |
| `matrix_custom` | Custom animations: LittleFS storage (`/anims/<id>.json`), validation, `animateCustom()` rendering. See [MATRIX_ANIMATIONS.md](MATRIX_ANIMATIONS.md) | `matrix8x8_internal.h`, LittleFS |
| `morf_presence` | morfSystem ecosystem: morfBeacon heartbeat (`web_ui` capability), `/status` document. Emitter vendored in `third_party/morf/beacon-arduino/` | `config.h` |
| `device_settings` | Device name (mDNS) and OLED display mode, with validation and NVS persistence | `nvs_store` |
| `network_manager` | Multi-network Wi-Fi, background reconnection every 10 s, mDNS, ArduinoOTA; starts the web server once Wi-Fi is up | `web_interface`, `device_settings`, `secrets.h` |
| `web_interface` | HTTP routes, JSON state, web OTA upload | garland, matrix, `device_settings`, `display_presenter` |
| `web_pages` / `web_styles.h` | HTML/CSS of the dashboard and update page | garland, matrix, `device_settings` |
| `display_oled` | U8g2 driver: boot screen, status screen, decorative animation. Knows no business module | `board_config` |
| `display_presenter` | Reads garland/matrix/device state, formats it, calls `display_oled` | garland, matrix, `device_settings`, `display_oled` |
| `nvs_store.h` | RAII wrapper over `nvs_open/get/set/commit/close` | ESP-IDF NVS |

## Boot sequence

1. `Serial`, NVS initialisation (erased if full or incompatible).
2. Buttons attached.
3. `loadDeviceSettings()` → `setupDisplay()` → boot screen.
4. `setupGarland()` (starts the 10 s intro) → `setupMatrix8x8()` (loads its own settings) → `loadGarlandSettings()`.
5. `networkConnect()`: up to 10 s, progress shown on the boot screen. On success mDNS, ArduinoOTA and the web server start.
6. `loop()`: buttons → garland → matrix → `networkLoop()` → heartbeat LED → OLED refresh (200 ms).

If Wi-Fi is unavailable at boot the garland works normally; `networkLoop()` retries every 10 s and starts the services as soon as the connection succeeds.

## Persistence (NVS)

| Namespace | Keys | Owner |
|---|---|---|
| `garland` | `mode`, `animation`, `autoInterval`, `motionDuration` | `garland_control` |
| `garland` | `device_name`, `display_mode` | `device_settings` (kept in the same namespace for compatibility) |
| `matrix8x8` | `animation`, `theme`, `brightness`, `anim_interval` | `matrix8x8_control` |

Animation and mode ids are range-checked when loaded (an invalid one is ignored and the default kept); the matrix interval is clamped. `POST /erase` wipes the whole NVS partition.

## Web API

All routes are served on port 80. Routes that change state or destroy data accept **POST only** (a GET returns 405). Setting routes validate their integer argument and answer 400 when it is missing or out of range.

| Route | Method | Parameter | Effect |
|---|---|---|---|
| `/` | GET | | Dashboard |
| `/status` | GET | | morfSystem detail (`morfbeacon/1`: app, version, state, metrics, offered API) |
| `/healthz` | GET | | Liveness check (200) |
| `/api/state` | GET | | Full state as JSON (animations, mode, brightness...) |
| `/animation` | GET | `id` 0..`ANIM_COUNT`-1 | Garland animation |
| `/mode` | GET | `id` 0..`MODE_COUNT`-1 | Operating mode |
| `/auto_interval` | GET | `ms` | Garland Auto interval (clamped by the setter) |
| `/motion_duration` | GET | `ms` | On-time after motion |
| `/matrix_animation` | GET | `id` | Matrix animation |
| `/matrix_theme` | GET | `id` 0..`MATRIX_THEME_COUNT`-1 | Theme played by Auto mode; starts Auto |
| `/matrix_brightness` | GET | `value` 0..255 | Matrix brightness |
| `/matrix_interval` | GET | `ms` | Matrix Auto interval |
| `/display_mode` | GET | `id` | OLED mode (animated / static / off) |
| `/matrix` | GET | | Custom animation editor page |
| `/api/anims` | GET | | List of custom animations (JSON) |
| `/api/anim` | GET | `id` | One custom animation (JSON) |
| `/api/anim` | POST | `id` (optional), JSON body | Create / replace a custom animation |
| `/api/anim_delete`, `/api/anim_play` | POST | `id` | Delete / play a custom animation |
| `/api/preview` | POST | JSON `{palette, px}` | Show the frame being edited live on the matrix (expires after 4 s) |
| `/api/preview_stop` | POST | | Stop the live preview |
| `/device_name` | GET, POST | `name` (POST) | Read / change the mDNS name (`[A-Za-z0-9_-]`, 1-32 chars) |
| `/save`, `/load` | POST | | Persist / reload garland and matrix settings |
| `/erase` | POST | | Erase NVS |
| `/reboot` | POST | | Restart |
| `/update` | GET, POST | firmware file | OTA page / upload |

There is **no authentication** on the web interface or on OTA: deploy on a trusted network.

## Adding an animation

**Matrix** (`matrix8x8_*`):

1. Add `MATRIX_ANIM_MYNAME` to the `Matrix8x8Animation` enum in `matrix8x8_control.h`, **before** `MATRIX_ANIM_AUTO`.
2. Write `void animateMyName()` in `matrix8x8_animations.cpp` (use `setPixel`, `clearMatrix`, `animationStartTime`..., end with `matrix.show()`) and declare it in `matrix8x8_internal.h`.
3. Add `{"My Name", animateMyName, MATRIX_THEME_xxx}` (theme: see `MatrixTheme`) to the `ANIMATIONS` table in `matrix8x8_control.cpp`, **at the same index as the enum value**. A `static_assert` fails the build if the table does not have exactly `MATRIX_ANIM_COUNT` entries; keep the order identical to the enum.

The web UI, Auto mode, button cycling and persistence pick the new animation up from the table and the enum.

**Garland** (`garland_control`): add the enum value before `ANIM_AUTO`, a name in `animationNames`, the function, and its entry in `ANIMATION_RUNNERS` (also guarded by a `static_assert`).

## File storage (LittleFS)

Custom animations are files on the `spiffs` partition (1.4 MB with `default.csv`), mounted by `customBegin()` at boot (formatted on first run). A firmware update does not erase it.

## Build environments

| Environment | Board | Notes |
|---|---|---|
| `esp32s3_supermini` (default) | `esp32s3-garland-4mb` (custom, `boards/`) | `TARGET_ESP32S3_MINI`, PSRAM enabled |
| `esp32s3_mini` | same | alias (`extends`) |
| `esp32wroom` | `esp32dev` | `TARGET_ESP32_WROOM`, `default.csv` partitions |
| `esp32devkitc` | `esp32dev` | `TARGET_ESP32_CLASSIC` |

`PROJECT_VERSION` and `ENABLE_DEBUG_LOG` are set once in `[env]`.

## Versioning

See [CHANGELOG.md](../CHANGELOG.md).
