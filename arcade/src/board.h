// Hardware and screen facts shared by every game in the arcade firmware.
// Portrait 240x320, ILI9341 + XPT2046 on the Marauder v4 wiring.
#pragma once
#include <Arduino.h>

namespace board {

constexpr int kW = 240;
constexpr int kH = 320;
constexpr int kSdCsPin = 12;  // SD shares the TFT SPI bus: keep CS high.
// Marauder v4 portrait (rotation 0) touch calibration.
constexpr uint16_t kTouchCal[5] = {275, 3494, 361, 3528, 4};

constexpr uint32_t kTouchReleaseMs = 35;  // ride out resistive-panel dropouts
constexpr uint32_t kTapLockoutMs = 700;   // ignore taps this long after a screen change

// Small "MENU" button in the top-right corner of every game HUD / title.
constexpr int kMenuBtnX = 200, kMenuBtnY = 2, kMenuBtnW = 38, kMenuBtnH = 16;
// Touch hit area (a bit larger than the drawn box).
constexpr int kMenuHitX = 188, kMenuHitY = 26;  // x >= 188 and y <= 26

}  // namespace board
