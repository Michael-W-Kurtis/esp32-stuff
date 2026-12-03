# Third-party code

## Asteroids (`arcade/src/asteroids/`)

Ported from **MultiArcade** by Patrick Mortara: https://github.com/mortara/MultiArcade
(commit `92f2b93`). Licensed under the **MIT License**, Copyright (c) 2023 Patrick Mortara.
The full license text is in `arcade/src/asteroids/LICENSE-MultiArcade`. Each ported source
file starts with a notice naming the original project, author and license, and the changes
made for this repository are marked `PORT:` in the code and summarised in `README.md`.

Candidates that were looked at and not used:

- [forgevolt/VectorArcade](https://github.com/forgevolt/VectorArcade) (MIT): its games are
  written against the FabGL graphics library (GPL-3.0), a different display driver and an
  analog joystick, and run on ESP32-PICO boards with PSRAM. Porting would have meant
  rewriting the rendering layer and pulling in a GPL dependency for the firmware.

## Libraries (not vendored)

- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) by Bodmer, installed by PlatformIO.
