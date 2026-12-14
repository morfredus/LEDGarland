# Matrix animations: review and custom editor

## 1. Review of the built-in animations

The 39 built-in animations are written as C++ functions (`matrix8x8_animations.cpp`). Reading them shows three families:

| Family | Count | Examples | How they work |
|---|---|---|---|
| **Pictures with a simple motion** | about 15 | Tree, Heart, Easter Egg, Chick, Reindeer, Gingerbread, Wreath, Bell, Gift, Presents, Bunny, Candy Cane, Santa, Stocking, Star | A bitmap or a few drawn shapes, plus a colour pulse or a blink |
| **Generators** | about 20 | Snow, Meteor, Confetti, Plasma, Matrix Rain, Campfire, Radar, Fireworks, Rainbow Wave, Disco Ball | Random numbers, physics (particles, heat spread) or maths (sine, hue) computed live; never the same twice |
| **Clock / counters** | 2 | Clock, Countdown | Depend on the time |

**Conclusion.** Writing each animation as code is the right tool for *generators* and cannot be replaced by data. For *pictures with a simple motion* code is a poor fit: changing a pixel or a colour means editing C++, rebuilding and flashing.

**Decision: a hybrid model.**

- The built-in animations stay as code (unchanged, backed up in `backup/animations-v5.8.0/` and in the git tag `v5.8.0`).
- New "picture" animations are **data**, made in the web editor (`/matrix`), stored in the device's flash, and editable at any time without rebuilding.
- Both kinds sit side by side: custom animations can be played alone, cycled with the *Custom* theme, or reached with the physical button.

Converting the built-in "pictures" to data was deliberately **not** done: their colour pulses would need re-drawing as many frames, and the result would not be identical. It can be done one by one later, if wanted.

## 2. The editor (`/matrix`, "Matrix editor" tab)

- **Grid 8x8**: click or drag to paint; tools: pencil, eraser, fill, clear.
- **Palette**: up to 16 colours; the first is "off". Change the selected colour with the colour picker, add colours with *+ Colour*.
- **Frames**: up to 32 per animation. Add an empty frame, duplicate, delete, reorder (◀ ▶), set each frame's duration (40 ms to 10 s) or apply one duration to all.
- **Live preview** in the page, at the real speed.
- **Live display on the matrix**: while the editor is open, the frame you are editing is shown on the physical matrix as you draw (checkbox *Show live on the matrix*, on by default). It takes priority over any animation, even if the matrix is off, and stops by itself 4 seconds after the editor is closed. Starting an animation with *Play* switches it off so the animation is visible; tick the box to turn it back on.
- **Save**, *Save and play on the matrix*, *Save a copy*, **Delete**. Up to 16 custom animations, kept across reboots and firmware updates.

On the dashboard, the matrix card lists **My animations**: one click plays one. In the **Theme** selector, *Custom* makes Auto mode cycle through your animations only. With the physical button, the custom animations follow the built-in ones.

## 3. File format

Stored in LittleFS as `/anims/<id>.json` (id 0 to 15):

```json
{"name":"Heart","palette":["#000000","#ff0000"],
 "frames":[{"ms":400,"px":"0000000001100110..."},{"ms":400,"px":"..."}]}
```

`px` has exactly 64 hexadecimal characters: the palette index of each pixel, row by row from top to bottom. The firmware validates everything on save (name 1-20 characters, 2-16 colours `#rrggbb`, 1-32 frames, durations 40-10000 ms, pixels inside the palette, 6 KB maximum) and rejects invalid files with a readable message.

You can edit these files by hand through the API (`GET /api/anim?id=N`, `POST /api/anim?id=N`) if you prefer text.

## 4. Technical notes

- Live display: the page posts the current frame (`POST /api/preview`, palette + 64 pixels) at each change, at most one request at a time, and again every 1.5 s as a keep-alive; the device drops the preview after 4 s without news (`CUSTOM_PREVIEW_TIMEOUT_MS`) and `/api/preview_stop` ends it immediately. Nothing is saved.
- Module `matrix_custom.cpp`: storage, validation, and `animateCustom()` which draws the current frame and advances by duration. It loads one animation at a time in RAM (about 2.3 KB).
- `MATRIX_ANIM_CUSTOM` is placed **after** `MATRIX_ANIM_AUTO` in the enum so that ids saved by earlier versions stay valid.
- Flash: the `spiffs` partition (1.4 MB with `default.csv`) is used through LittleFS; `board_build.filesystem = littlefs` is set in `platformio.ini`. A firmware update (OTA or USB) does not erase it. An *erase flash* does.
- Like the rest of the web interface, the editor API has **no authentication**.
