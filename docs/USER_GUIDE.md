# User Guide - LED-Garland-Anim v5.6.3

*This document is valid from version 5.6.3.*


## Supported Platforms
- ESP32 Classic (IdeaSpark/DevKitC)
- ESP32 Wroom
- ESP32-S3 Mini (esp32s3_mini)
- ESP32-S3 Super Mini (esp32s3_supermini)

> 📌 **OLED SSD1306 (I2C) display supported on all platforms if connected (see per-board pins in PIN_MAPPING)**

Complete user guide for the LED-Garland-Anim LED garland and 8x8 matrix animation controller (ESP32 Classic IdeaSpark/DevKitC, ESP32 Wroom, ESP32-S3 Mini, ESP32-S3 Super Mini) — all platforms compatible with OLED SSD1306 (I2C).

**Document version: v5.6.3 (2026-02-01)**

---

## Table of Contents

1. [First Startup](#first-startup)
2. [Physical Controls](#physical-controls)
3. [Web Interface](#web-interface)
4. [OLED Display](#oled-display)
5. [Operating Modes](#operating-modes)
6. [Garland Animations](#garland-animations)
7. [Matrix Animations](#matrix-animations)
8. [Motion Sensor Auto-Detection](#motion-sensor-auto-detection)
9. [Configuration Persistence](#configuration-persistence)
10. [OTA Updates](#ota-updates)
11. [Troubleshooting](#troubleshooting)

---

## First Startup

### What to Expect
1. **OLED SSD1306** displays "Connecting to WiFi..."
2. **LED_BUILTIN** blinks blue during WiFi connection
3. After connection, **IP address** displayed for 3 seconds
4. **Garland** plays a 10-second intro animation (Fade Alternate), then switches to saved animation/mode
5. **8x8 Matrix** starts with saved animation
6. **LED_BUILTIN** turns green when ready

### Note Your IP Address
Write down the IP address shown on the OLED screen or check your router's DHCP list. You'll need it to access the web interface.

Example: `192.168.1.100`

---

## Physical Controls

### Button Locations (since v5.3.4)
- **BUTTON_BOOT**: GPIO 0 (on board)
- **USER BUTTON**: GPIO 16 (front panel or external)

### Button Functions (since v5.3.4)
- **USER BUTTON (GPIO 16):**
	- 1 click: next garland animation
	- 2 clicks: next matrix animation
	- long press: change global mode
- **BUTTON_BOOT (GPIO 0):** Long press = reboot (unchanged)

---

## Web Interface

### Features
- **Radio Button Grids**: All selections use intuitive radio buttons (no dropdowns)
- **Responsive Layout**: 2 columns on desktop, 1 column on mobile (<600px)
- **Instant Updates**: No "Apply" buttons - changes apply immediately
- **Visual Feedback**: Selected items highlighted in green, inline confirmation messages

### Access
- Open browser and navigate to the IP address shown on the OLED display
- Example: `http://192.168.1.100`

### Dashboard Sections

#### 1. Garland Parameters Card
- **Animation Selection**: 11 animations (radio buttons, 2 columns)
- **Mode Selection**: 3 operating modes (radio buttons)
- **Auto Mode Interval**: Duration of each animation in Auto mode (5-300 seconds)
- **Motion Detection Duration**: How long lights stay on after motion (5-600 seconds)
- **Actions**: Save, Restore, Erase configuration buttons

#### 2. 8x8 NeoPixel Matrix Card
- **Theme selection**: All / Christmas / Party / Easter / Modern / Custom, played in Auto mode
- **My animations**: your own animations (one click to play); the **Matrix editor** tab creates and edits them, see [MATRIX_ANIMATIONS.md](MATRIX_ANIMATIONS.md)
- **Animation Selection**: 39 festive animations (radio buttons, 2 columns)
- **Brightness Control**: Slider (0-255) with live preview
- **Current Animation Display**: Shows active animation name

#### 3. WiFi Network Card
- **SSID**: Network name
- **IP Address**: Current device IP

#### 4. Action Buttons
- **Refresh**: Reload page data
- **OTA Update**: Upload new firmware via browser
- **Reboot**: Restart ESP32 (requires double-click confirmation)

---


## OLED SSD1306 (I2C) Display

- **128x64 or 128x32 monochrome display** (SSD1306, I2C)
- **Universal display**: supported on all platforms if connected (see per-board pins in PIN_MAPPING)
- **Startup screen**: project name, version, WiFi progress
- **Main screen**: project name, version, IP address, mode, garland + matrix animations
- **Display mode selection** (Animated, Static, Off) from the web interface
- **Automatic persistence** (NVS, restored at boot)
- **Immediate effect, no reboot**

---

## Operating Modes

The system offers 3 operating modes:

### 1. Permanent Mode (MODE_PERMANENT)
- **Garland**: Always on
- **Matrix**: Always on
- **Use Case**: Continuous decoration, indoor display
- **Power**: Higher consumption (both devices always active)

### 2. Motion Detection - All (MODE_MOTION_TRIGGER)
- **Garland**: Activates on motion detection
- **Matrix**: Activates on motion detection (synchronized with garland)
- **Duration**: Stays on for configured time after last motion (default: 30 seconds)
- **Use Case**: Energy-saving mode for hallways, entryways
- **Power**: Lower consumption (devices sleep when no motion)

### 3. Motion Detection - Garland Only (MODE_MOTION_MATRIX_INDEPENDENT)
- **Garland**: Activates on motion detection
- **Matrix**: Always on (independent of motion)
- **Use Case**: Matrix provides ambient light, garland activates for special effect
- **Power**: Medium consumption (matrix always on, garland on-demand)

### Mode Indicators
- **Web Interface**: Current mode shown with radio button selection
- **OLED Display**: Mode displayed in status bar
- **LED_BUILTIN**: Green when ready, blue during WiFi connection

---

## Clock Animation (since v5.3.2)

A realistic analog clock animation is available on the 8x8 matrix. It features a true-to-life red second hand:
- **Smooth movement**: the second hand advances continuously, not in steps, for a natural look.
- **Inertia effect**: the hand exhibits a subtle bounce at each second, mimicking a high-end mechanical clock.
- **Full length**: the hand reaches the edge of the dial for maximum readability.
- **Synchronization**: the hand completes a full rotation in 60 seconds, synced to system time.

This animation can be selected from the matrix animation list via the web interface or physical buttons.

---

## Garland Animations

**Total: 11 animations**

| # | Name | Description |
|---|------|-------------|
| 0 | **Off** | Garland disabled |
| 1 | **Fade Alternate** | Smooth fading between two LED sets |
| 2 | **Blink Alternate** | Fast blinking alternation |
| 3 | **Pulse** | Synchronized pulsing effect |
| 4 | **Breathing** | Slow breathing effect (inhale/exhale) |
| 5 | **Strobe** | Rapid strobe light effect |
| 6 | **Heartbeat** | Double-beat heartbeat pattern |
| 7 | **Wave** | Traveling wave effect |
| 8 | **Sparkle** | Random sparkle effect |
| 9 | **Meteor** | Meteor shower effect |
| 10 | **Auto** | Automatically cycles through all animations |

### Auto Mode Behavior
- Cycles through animations 1-9 (excluding Off and Auto itself)
- Default interval: 30 seconds per animation
- Configurable: 5-300 seconds via web interface
- Works in all operating modes

### Garland & Matrix Auto Modes Are Independent
The **garland** and **matrix** have **separate Auto mode intervals**:

- **Garland Auto Mode**: Uses "Auto Mode Interval" setting in web interface
- **Matrix Auto Mode**: Uses "Matrix Animation Interval" setting in web interface
- Both can run simultaneously with different animation cycle durations
- Each interval is saved independently and restored on restart

**Example:** Garland cycles every 20 seconds while matrix cycles every 45 seconds.

---

## Matrix Animations

**Total: 39 animations** (8x8 NeoPixel WS2812B-64 matrix), grouped in themes:

| Theme | Animations |
|---|---|
| **Christmas** (19) | Star, Meteor, Shooting Star, Santa, Tree, Bell, Snow, Gift, Candle, Snowflake, Candy Cane, Wreath, Stocking, Reindeer, Gingerbread, Hot Cocoa, Fireplace, Northern Lights, Presents |
| **Party / New Year** (7) | Fireworks, Champagne, Countdown, Confetti, Clock, Party Popper, Disco Ball |
| **Easter** (4) | Easter Egg, Bunny, Chick, Flowers |
| **Modern** (9) | Rainbow Wave, Sparkle Rain, Plasma, Matrix Rain, Spiral, Heart, Stars Field, Campfire, Radar |
| **All** | Every animation |

### Playing a theme

In the matrix card, **"Automatic playback by theme"** offers *All*, *Christmas*, *Party*, *Easter* and *Modern*. Choosing one starts the **Auto** animation, which then cycles only through that theme's animations, each for the matrix interval (5-300 s). The theme is saved and restored at boot; choosing **Auto** in the animation list afterwards plays the saved theme. Selecting a single animation plays it alone, regardless of the theme.

See the web interface for the full list and live preview.

---

## Motion Sensor Auto-Detection

### Supported Sensors (GPIO 35)

- **PIR Sensor (HC-SR501)**: Idle LOW, motion HIGH
- **Doppler Radar (RCWL-0516)**: Idle HIGH, motion LOW (inverted logic)

### Auto-Detection Feature
The firmware automatically detects which sensor type is connected:
1. Reads initial state on startup
2. Determines sensor type (PIR or Radar)
3. Adapts detection logic accordingly
4. **No configuration required** - plug and play

### Wiring
Connect sensor to GPIO 35 (see [docs/PIR_SENSOR_SETUP.md](PIR_SENSOR_SETUP.md) and [docs/RADAR_SENSOR_SETUP.md](RADAR_SENSOR_SETUP.md))

---

## Configuration Persistence

All settings are saved to ESP32's NVS (Non-Volatile Storage):

**Garland Settings:**
- Current animation
- Operating mode
- Auto mode interval (ms)
- Motion detection duration (ms)

**Matrix Settings:**
- Current animation
- Brightness level

### How It Works
- **On Startup**: Loads last saved configuration (or defaults if none)
- **On Change**: Automatically saves when changed via web interface
- **Persistence**: Survives reboots and power cycles
- **No User Action**: Fully automatic

---

## OTA Updates

### Web-Based OTA (Recommended)
See detailed guide: [docs/OTA_UPDATE.md](OTA_UPDATE.md)

1. Click "OTA Update" button on dashboard
2. Select compiled `.bin` file
3. Click "Upload Firmware" (requires double-click confirmation)
4. Wait for progress bar to complete
5. Device reboots automatically with new firmware

**Firmware Location**: `.pio/build/esp32devkitc/firmware.bin` (after PlatformIO build)

### PlatformIO OTA (Alternative)
```bash
pio run -e esp32devkitc -t upload --upload-port 192.168.1.100
```
Replace IP with your device's address.

---

## Troubleshooting

For detailed troubleshooting, see [TROUBLESHOOTING.md](TROUBLESHOOTING.md)

### Common Issues

**WiFi Not Connecting**
- Check WiFi credentials in `include/wifi_config.h`
- Verify router is powered on and in range
- Check serial monitor for connection logs

**Matrix Not Working**
- Verify matrix data pin connection
- Check 5V power supply (adequate current for 64 LEDs)
- Test different animations to isolate issue

**Motion Sensor Not Triggering**
- Verify GPIO 35 connection
- Check sensor power (3.3V or 5V depending on sensor)
- Adjust sensitivity on PIR sensor
- Test in different location (avoid heat sources)

**Web Interface Not Loading**
- Verify device IP address on OLED
- Check if device and computer are on same network
- Try different browser
- Disable VPN/proxy

---

**End of User Guide**
**Version: v5.3.2 (2026-01-22)**
