# esp32-stuff

Hardware playground for a DIY [ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder) (v4 wiring), built around an [AITRIP ESP32-WROOM-32 USB-C DevKit](https://www.amazon.com/dp/B0CR5Y2JVD) and a [2.8" 320×240 ILI9341 SPI TFT with XPT2046 resistive touch and an SD slot](https://www.amazon.com/dp/B0CCHXX1Z9).

`lander/` is a native **Lunar Lander** game for that board: vector graphics, touch buttons, portrait orientation, no emulator and no ROMs.

## `lander/` — Lunar Lander

PlatformIO project for the `esp32dev` board (Arduino framework + [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) 2.5.43, configured entirely through `build_flags` in `platformio.ini`).

### Gameplay

Land softly on a flat pad. Gravity pulls you down, thrust pushes along the direction the lander points, and fuel is limited.

- **Safe landing:** both feet on a pad, within **15°** of upright, vertical speed ≤ **4.0**, horizontal speed ≤ **2.5**. Anything else (wrong spot, too fast, tilted) is a crash and ends the run.
- **Pads** are marked `x1`, `x2`, `x5`: narrower pads pay more. Points = (100 + fuel/10) × multiplier.
- **Levels:** each landing starts a new random level with more gravity and narrower pads; from level 3 the easy `x1` pad is gone. Leftover fuel carries over (+600, capped at 1200).
- **HUD** (top): score, level, high score, fuel (number and bar), altitude, horizontal speed `HS`, vertical speed `VS` (positive = falling), and angle `ANG`. `HS`/`VS`/`ANG` are **green when safe to land and red when too fast or tilted**.
- The high score is saved in the ESP32's NVS flash (survives power cycles).

### Controls (touch strip along the bottom, 50 px)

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

### How it is drawn

The whole screen is composed in one 8-bit (RGB332) 240×320 sprite (about 77 KB of RAM) and only the rectangles that changed are pushed over SPI: the moving lander and flame each frame, the HUD about 12 times a second, and the buttons only when pressed or released. There is no flicker and it should run at roughly 40-60 fps. The serial monitor prints fps and free heap every 2 s.

### Source layout (`lander/src`)

| File | What it does |
| --- | --- |
| `config.h` | Pins, screen layout, **all tuning constants** (gravity, thrust, rotation, fuel, landing limits, touch zones, timing) |
| `terrain.*` | Random jagged terrain, landing pads, starfield |
| `physics.*` | Lander state, flight step, hull geometry, touchdown / crash rules |
| `effects.*` | Crash explosion (sparks and the hull outline flying apart) |
| `input.*` | XPT2046 touch → left / right / thrust zones, tap detection |
| `render.*` | Sprite drawing, HUD, buttons, title and panels, dirty-rectangle pushes |
| `game.*` | State machine (title → play → landed / crashed), scoring, NVS high score |
| `main.cpp` | `setup()` / `loop()` |

The original display + touch test is kept in `lander/examples/bringup/main.cpp` and builds as the `bringup` environment.

### Build and flash from macOS

1. Back up the current Marauder firmware first (see below). Flashing this overwrites it.
2. Install PlatformIO Core and the CP210x USB driver if you haven't (`brew install platformio`; the board's CP2102 shows up as `/dev/cu.usbserial-0001` or `/dev/cu.SLAB_USBtoUART`).
3. Build, upload and watch the serial log:

   ```bash
   cd lander
   pio run                                   # build (default env: lander)
   pio run -t upload --upload-port /dev/cu.usbserial-0001
   pio device monitor --port /dev/cu.usbserial-0001 --baud 115200
   ```

   `pio run -t upload` alone usually auto-detects the port. Hold the BOOT button if the chip does not enter download mode.

4. To flash the display/touch test instead: `pio run -e bringup -t upload`.

### Things to check / tune

All in [`lander/src/config.h`](lander/src/config.h):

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

Other settings used by the game:

- Display: ILI9341, 240×320, rotation 0 (portrait)
- SPI write 27 MHz (actually 26.67 MHz), SPI read 20 MHz, touch SPI 2.5 MHz
- Portrait touch calibration (`TFT_SHIELD`): `{ 275, 3494, 361, 3528, 4 }`
- Landscape calibration, if you later use rotation 1: `{ 391, 3491, 266, 3505, 7 }`

The game (and the bring-up test) hold GPIO 12 high so a mounted SD card stays off the shared bus. Firmware for this hardware is Marauder's `_old_hardware.bin` (OG / v4), not a v6 binary.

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
