# esp32-stuff

Hardware playground for a DIY [ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder) (v4 wiring), built around an [AITRIP ESP32-WROOM-32 USB-C DevKit](https://www.amazon.com/dp/B0CR5Y2JVD) and a [2.8" 320×240 ILI9341 SPI TFT with XPT2046 resistive touch and an SD slot](https://www.amazon.com/dp/B0CCHXX1Z9).

The long-term goal is a native **Lunar Lander** game on this board. `lander/` is the first step: a display and touch bring-up sketch, not the game yet. It paints a test pattern and draws a yellow dot wherever the screen is touched, using the official Marauder v4 pin map and portrait touch calibration.

## `lander/` — display + touch test

PlatformIO project for the `esp32dev` board. TFT_eSPI is configured entirely through `build_flags` in `platformio.ini` (no library `User_Setup.h` edits).

### Build and flash from macOS

1. Back up the current Marauder firmware first (see below). Flashing this sketch will overwrite it.
2. Install the [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) CLI if you do not already have it, for example:

   ```bash
   pip3 install -U platformio
   ```

3. Plug in the board's USB-C port (CP2102). If no serial device appears, install Silicon Labs' CP210x USB-to-UART driver, then unplug and replug.
4. List ports, then build, upload, and watch the serial log:

   ```bash
   pio device list

   cd lander
   pio run
   pio run -t upload
   pio device monitor
   ```

   If PlatformIO does not auto-detect the port, pass it explicitly. On macOS it is often `/dev/cu.SLAB_USBtoUART` or `/dev/cu.usbserial-*`:

   ```bash
   pio run -t upload --upload-port /dev/cu.SLAB_USBtoUART
   pio device monitor --port /dev/cu.SLAB_USBtoUART --baud 115200
   ```

   Hold the BOOT button if the chip does not enter download mode.

A successful upload should show color bars, a pin summary, and the prompt to touch the screen. Touch coordinates are also printed on the serial monitor at 115200 baud.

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

Other settings used by the sketch:

- Display: ILI9341, 240×320, rotation 0 (portrait)
- SPI write 27 MHz (actually 26.67 MHz), SPI read 20 MHz, touch SPI 2.5 MHz
- Portrait touch calibration (`TFT_SHIELD`): `{ 275, 3494, 361, 3528, 4 }`
- Landscape calibration, if you later use rotation 1: `{ 391, 3491, 266, 3505, 7 }`

The sketch holds GPIO 12 high so a mounted SD card stays off the shared bus during this test. Firmware for this hardware is Marauder's `_old_hardware.bin` (OG / v4), not a v6 binary.

## Back up Marauder before flashing anything else

The board is a typical 4 MB WROOM-32 (confirm with Device Info or `esptool.py flash_id` if unsure). With the CP2102 USB-C port connected:

```bash
# macOS: often /dev/cu.SLAB_USBtoUART or /dev/cu.usbserial-*
# Linux: often /dev/ttyUSB0    Windows: COMx
pip3 install esptool
esptool.py --chip esp32 --port PORT --baud 115200 read_flash 0 0x400000 marauder_v4_backup.bin
```

Hold BOOT if the chip does not enter download mode. Keep that 4 MB file somewhere safe.

Restore the raw backup:

```bash
esptool.py --chip esp32 --port PORT --baud 460800 write_flash --flash_size 4MB 0x0 marauder_v4_backup.bin
```

Or reinstall Marauder from the [web installer](https://justcallmekoko.github.io/MarauderInstaller/):

1. Open the installer in a desktop Chromium-based browser.
2. Choose **Catalog firmware**.
3. Hardware target: **OG Marauder** (Marauder v4 / old hardware). The matching asset suffix is `_old_hardware.bin`. Do not pick a v6 / v6.1 binary.
4. Pick a release (v1.9.1 is `esp32_marauder_v1_9_1_20260103_old_hardware.bin`).
5. Use **Clean / first install** after replacing Marauder with this sketch (or any non-Marauder firmware). **Update existing installation** only if Marauder is already on the board.
6. Connect the USB serial device and flash.

See also the [Marauder v4 wiki](https://github.com/justcallmekoko/ESP32Marauder/wiki/marauder-v4) and [Update Firmware](https://github.com/justcallmekoko/ESP32Marauder/wiki/Update-Firmware).
