# esp32-stuff

Hardware playground for a DIY [ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder) (v4 wiring), built around an [AITRIP ESP32-WROOM-32 USB-C DevKit](https://www.amazon.com/dp/B0CR5Y2JVD) and a [2.8" 320×240 ILI9341 SPI TFT with XPT2046 resistive touch and an SD slot](https://www.amazon.com/dp/B0CCHXX1Z9).

`arcade/` is one firmware with a **boot menu** and two native vector-style games for that board, in portrait orientation with on-screen touch buttons (no emulator, no ROMs):

- **LUNAR LANDER**: written for this project.
- **ASTEROIDS**: a **port of the Asteroids game from [mortara/MultiArcade](https://github.com/mortara/MultiArcade)** (MIT, see [Credits](#credits-and-licences)).

## `arcade/` — menu + Lunar Lander + Asteroids

PlatformIO project for the `esp32dev` board (Arduino framework + [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) 2.5.43, configured entirely through `build_flags` in `platformio.ini`). It was called `lander/` before the menu and Asteroids were added.

### Boot menu and leaving a game

On power-up you get two big buttons: **LUNAR LANDER** and **ASTEROIDS**. Tap one to start it.

- Every game screen (title, play, landed / game over) has a small **MENU** button in the **top-right corner**. Tap it to quit to the menu at any time.
- After a game over, tap the screen to go back to that game's title screen, then tap **MENU** to return to the menu (or tap to play again).
- The display, the 8-bit sprite and touch are initialised once at boot and **shared**. Each game is created when you pick it and deleted when you leave, so its memory is freed (the serial monitor prints free heap when a game starts and when you are back at the menu).

### Lunar Lander

#### Gameplay

Land softly on a flat pad. Gravity pulls you down, thrust pushes along the direction the lander points, and fuel is limited.

- **Safe landing:** both feet on a pad, within **15°** of upright, vertical speed ≤ **4.0**, horizontal speed ≤ **2.5**. Anything else (wrong spot, too fast, tilted) is a crash and ends the run.
- **Pads** are marked `x1`, `x2`, `x5`: narrower pads pay more. Points = (100 + fuel/10) × multiplier.
- **Levels:** each landing starts a new random level with more gravity and narrower pads; from level 3 the easy `x1` pad is gone. Leftover fuel carries over (+600, capped at 1200).
- **HUD** (top): score, level, high score, fuel (number and bar), altitude, horizontal speed `HS`, vertical speed `VS` (positive = falling), and angle `ANG`. `HS`/`VS`/`ANG` are **green when safe to land and red when too fast or tilted**.
- The high score is saved in the ESP32's NVS flash (survives power cycles).

#### Controls (touch strip along the bottom, 50 px)

```
+-----------+-------------------+-----------+
|    <      |      THRUST       |     >     |
| rotate L  |  hold to burn,    | rotate R  |
|           |  tap for a puff   |           |
+-----------+-------------------+-----------+
```

- **◀ / ▶** rotate while held. Rotation is quick, so a short tap turns the lander a useful amount.
- **THRUST** (the wider middle button) burns only while held. A quick tap gives a short burn — useful for killing a little speed — and even a 1–2 frame tap still shows a visible puff (the flame is held on screen for at least 100 ms). The 35 ms release debounce is unchanged, so a resistive-panel dropout mid-hold does not cut the burn.
- You cannot hold rotate and thrust at the same time: the XPT2046 is single-touch, and two fingers read as one point halfway between them. Alternate a rotate tap and a thrust tap instead.
- Title / landed / crashed screens: tap anywhere (after a short 0.7 s lockout so a stray tap doesn't skip them).

### Asteroids

Rotate, thrust, and shoot the rocks. Big rocks split into smaller ones, a cleared screen starts the next level (more rocks), you have 3 ships, and the high score is saved in NVS. Rules, shapes, spawning and collisions are the original MultiArcade game's.

#### Controls (touch strip along the bottom, 50 px)

```
+--------+--------+--------+--------+
|   <    |   >    | THRUST |  FIRE  |
| rotate | rotate |  hold  |  hold  |
+--------+--------+--------+--------+
```

- **◀ / ▶** rotate the ship while held, and **auto-fire while you rotate** (limited by the 0.3 s reload).
- **THRUST** accelerates in the direction the nose points; there is no drag, so tap it and drift (speed is capped).
- **FIRE** shoots while held (when you are not rotating).
- Tap anywhere on the title / game-over screens to start / continue; **MENU** (top right) quits to the menu.

Why this scheme: the XPT2046 only reports **one** finger, so rotate + fire, or rotate + thrust, can never be held together. Auto-fire while rotating is the one pairing that matters most (sweeping and shooting), so it is built in; thrust is an inertial "tap and drift". Set `kAutoFireWhileRotating = false` in `asteroids/ast_config.h` to turn it off. I did not use "tap the play field to aim and fire": it needs a second aiming model and fights with the single-touch strip.

#### What was changed in the port

The upstream game ran on a 160×128 TFT with a rotary encoder, two buttons and a buzzer, and drew directly to the display by erasing and redrawing each object. Changes made here (all marked `PORT:` in the source, files carry the original copyright and license notice):

- **Input:** rotary encoder + buttons replaced by the four touch zones above; rotation is continuous (200°/s) instead of a fixed step per encoder click.
- **Display:** drawing goes into the shared 8-bit sprite; the field is cleared and redrawn each frame and only the changed rectangles are pushed to the panel (objects record their bounds). The per-object erase bookkeeping is gone.
- **Layout and scale:** portrait 240×320: HUD at the top, 246 px play field, control strip at the bottom; outlines scaled ×1.2 (ship ×1.6 more), asteroids drawn light grey (was dark grey), bullets drawn 2×2, the ship starts nose-up.
- **Game flow:** the stage machine (title → play → ship destroyed → game over) is kept; added tap-to-start / tap-to-continue, drifting rocks behind the title, a high score in NVS, a ship speed cap (the original had none) and the MENU button.
- **Sound removed** (no buzzer here); the `PlayTone` / `PlayNoise` call sites are noted in comments.
- Smaller things: everything is wrapped in `namespace ast`; `GameObject` has a virtual destructor; deleted objects stop counting as asteroids immediately.

Upstream commit used: [`92f2b93`](https://github.com/mortara/MultiArcade/commit/92f2b93) ("Use snprintf for HUD text and fix cannon shots").

### How it is drawn

The whole screen is composed in one 8-bit (RGB332) 240×320 sprite (about 77 KB of RAM) and only the rectangles that changed are pushed over SPI: the moving lander and flame each frame, the HUD about 12 times a second, and the buttons only when pressed or released. There is no flicker and it should run at roughly 40-60 fps. The serial monitor prints fps and free heap every 2 s.

### Source layout (`arcade/src`)

| File | What it does |
| --- | --- |
| `main.cpp` | `setup()` / `loop()`: inits the shared display + touch once, runs the menu, creates / deletes the games |
| `board.h` | Pins, SD CS, touch calibration, MENU button geometry (shared) |
| `display.*` | The shared TFT + the one 8-bit sprite, `pushRect`, the MENU button drawing |
| `input.*` | XPT2046 touch → position, press edge, release debounce, MENU hit test |
| `app.h` | The interface each game implements (`tick`, `wantsExit`, destructor frees everything) |
| `menu.*` | Boot menu |
| `lander/config.h` | Lander tuning constants |
| `lander/terrain.*` | Random jagged terrain, landing pads, starfield |
| `lander/physics.*` | Lander state, flight step, hull geometry, touchdown / crash rules |
| `lander/effects.*` | Crash explosion |
| `lander/render.*` | Lander HUD, buttons, title and panels, dirty-rectangle pushes |
| `lander/game.*` | Lander state machine, scoring, NVS high score |
| `asteroids/*` | The MultiArcade Asteroids port (`LICENSE-MultiArcade` lives here); `ast_config.h` has the port's tuning |

The original display + touch test is kept in `arcade/examples/bringup/main.cpp` and builds as the `bringup` environment (`pio run -e bringup -t upload`).

### Build and flash from macOS

1. Back up the current Marauder firmware first (see below). Flashing this overwrites it.
2. Install PlatformIO Core and the CP210x USB driver if you haven't (`brew install platformio`; the board's CP2102 shows up as `/dev/cu.usbserial-0001` or `/dev/cu.SLAB_USBtoUART`).
3. Build, upload and watch the serial log:

   ```bash
   cd arcade
   pio run                                   # build (default env: arcade)
   pio run -t upload --upload-port /dev/cu.usbserial-0001
   pio device monitor --port /dev/cu.usbserial-0001 --baud 115200
   ```

   `pio run -t upload` alone usually auto-detects the port. Hold the BOOT button if the chip does not enter download mode.

4. To flash the display/touch test instead: `pio run -e bringup -t upload`.

### Things to check / tune

Lunar Lander: [`arcade/src/lander/config.h`](arcade/src/lander/config.h). Asteroids (rotation speed, ship speed cap, reload, lives, auto-fire): [`arcade/src/asteroids/ast_config.h`](arcade/src/asteroids/ast_config.h).

Lunar Lander values:

| Want | Change |
| --- | --- |
| Easier / harder | `kGravityBase`, `kGravityPerLevel`, `kThrustAccel`, `kFuelStart`, `kFuelBurnRate` |
| More forgiving landings | `kMaxLandVy`, `kMaxLandVx`, `kMaxLandAngle` |
| Faster / slower turning | `kRotateRate` (180 deg/s; was 110) |
| Short-tap flame length | `kMinBurnVisualMs` |
| Button zones | `kLeftBtnR`, `kRightBtnL`, `kCtrlHitSlop` |
| Touch flicker while holding | `kTouchReleaseMs` |
| Pad size / terrain roughness | `kPadBaseW` / `kPadMinW` (and `rough` in `terrain.cpp`), `kTerrainMinY` / `kTerrainMaxY` |

Level 1 was tuned down after the first on-device session (old → new): gravity 14 → 11, thrust 44 → 48, rotate 110 → 180 deg/s, landing limits 12° / VS 3.0 / HS 2.0 → 15° / 4.0 / 2.5, x1/x2 pad widths 60/50 → 72/60. The level ramp (gravity +2 per level, pads shrink, x1 pad gone from level 3) is unchanged.

## Pin map (Marauder v4 / OG)

Taken from [ESP32Marauder v1.9.1](https://github.com/justcallmekoko/ESP32Marauder/tree/v1.9.1): [`User_Setup.h`](https://github.com/justcallmekoko/ESP32Marauder/blob/v1.9.1/User_Setup.h#L161-L171) / [`User_Setup_og_marauder.h`](https://github.com/justcallmekoko/ESP32Marauder/blob/v1.9.1/User_Setup_og_marauder.h#L179-L189), [`configs.h`](https://github.com/justcallmekoko/ESP32Marauder/blob/v1.9.1/esp32_marauder/configs.h) (`SD_CS`, rotation, `TFT_SHIELD`), [`Display.cpp`](https://github.com/justcallmekoko/ESP32Marauder/blob/v1.9.1/esp32_marauder/Display.cpp) (touch calibration), and the [IC Connections](https://github.com/justcallmekoko/ESP32Marauder/wiki/IC-Connections) wiki. TFT, touch, and SD share one SPI bus.

| Function | GPIO | 30-pin silkscreen |
| --- | --- | --- |
| TFT MOSI / Touch T_DI / SD MOSI | 23 | D23 |
| TFT MISO / Touch T_DO / SD MISO | 19 | D19 |
| TFT SCLK / Touch T_CLK / SD SCK | 18 | D18 |
| TFT CS | 17 | TX2 |
| TFT DC | 16 | RX2 |
| TFT RST | 5 | D5 |
| Backlight (LED) | 32 | D32 |
| Touch CS (XPT2046 T_CS) | 21 | D21 |
| Touch IRQ | not connected | — |
| SD CS | 12 | D12 |

Other settings used by the firmware:

- Display: ILI9341, 240×320, rotation 0 (portrait)
- SPI write 27 MHz (actually 26.67 MHz), SPI read 20 MHz, touch SPI 2.5 MHz
- Portrait touch calibration (`TFT_SHIELD`): `{ 275, 3494, 361, 3528, 4 }`
- Landscape calibration, if you later use rotation 1: `{ 391, 3491, 266, 3505, 7 }`

The firmware (and the bring-up test) holds GPIO 12 high so a mounted SD card stays off the shared bus. Firmware for this hardware is Marauder's `_old_hardware.bin` (OG / v4), not a v6 binary.

## Back up Marauder before flashing anything else

The board is a typical 4 MB WROOM-32 (confirm with Device Info or `esptool flash-id` if unsure). With the CP2102 USB-C port connected:

```bash
# macOS: often /dev/cu.SLAB_USBtoUART or /dev/cu.usbserial-*
# Linux: often /dev/ttyUSB0    Windows: COMx
brew install esptool   # or: pip3 install esptool (older versions call it esptool.py)
esptool --chip esp32 --port PORT --baud 115200 read-flash 0 0x400000 marauder_v4_backup.bin
```

Hold BOOT if the chip does not enter download mode. Keep that 4 MB file somewhere safe.

Restore the raw backup:

```bash
esptool --chip esp32 --port PORT --baud 460800 write-flash --flash-size 4MB 0x0 marauder_v4_backup.bin
```

Or reinstall Marauder from the [web installer](https://justcallmekoko.github.io/MarauderInstaller/):

1. Open the installer in a desktop Chromium-based browser.
2. Choose **Catalog firmware**.
3. Hardware target: **OG Marauder** (Marauder v4 / old hardware). The matching asset suffix is `_old_hardware.bin`. Do not pick a v6 / v6.1 binary.
4. Pick a release (v1.9.1 is `esp32_marauder_v1_9_1_20260103_old_hardware.bin`).
5. Use **Clean / first install** after replacing Marauder with this sketch (or any non-Marauder firmware). **Update existing installation** only if Marauder is already on the board.
6. Connect the USB serial device and flash.

See also the [Marauder v4 wiki](https://github.com/justcallmekoko/ESP32Marauder/wiki/marauder-v4) and [Update Firmware](https://github.com/justcallmekoko/ESP32Marauder/wiki/Update-Firmware).

## Credits and licences

- **Asteroids** is a port of the Asteroids game from [MultiArcade](https://github.com/mortara/MultiArcade) by **Patrick Mortara**, Copyright (c) 2023, **MIT License**. His copyright notice and license text are kept in [`arcade/src/asteroids/LICENSE-MultiArcade`](arcade/src/asteroids/LICENSE-MultiArcade) and in the header of every ported file; the modifications are listed above. See also [THIRD_PARTY.md](THIRD_PARTY.md).
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) by Bodmer (its own license) drives the display and the touch controller.
