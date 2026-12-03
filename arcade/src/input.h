// Raw touch input shared by all games (XPT2046 through TFT_eSPI, single touch).
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "board.h"

class Input {
 public:
  void begin(TFT_eSPI* tft) { tft_ = tft; }
  void update(uint32_t nowMs);  // call exactly once per frame (main loop does)

  bool touching = false;
  int16_t x = 0, y = 0;     // last touch position, screen pixels (portrait)
  bool pressEdge = false;   // finger went down during this update

  // True if a fresh press landed on the corner MENU button.
  bool menuPressed() const {
    return pressEdge && x >= board::kMenuHitX && y <= board::kMenuHitY;
  }

 private:
  TFT_eSPI* tft_ = nullptr;
  uint32_t lastRawMs = 0;
  bool prevTouching = false;
};
