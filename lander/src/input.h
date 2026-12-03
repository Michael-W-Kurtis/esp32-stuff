// Touch input: turns raw XPT2046 touches into button states and tap events.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"

class Input {
 public:
  void begin(TFT_eSPI* tft) { tft_ = tft; }
  void update(uint32_t nowMs);  // call once per frame

  // Raw state
  bool touching = false;
  int16_t x = 0, y = 0;     // last touch position, screen pixels (portrait)
  bool pressEdge = false;   // finger went down during this update

  // Control strip (held = true while a finger is in that zone)
  bool left = false, right = false, thrust = false;
  bool thrustDownEdge = false;       // THRUST just pressed
  bool thrustUpEdge = false;         // THRUST just released
  uint32_t thrustHeldMs = 0;         // how long it was held (valid on thrustUpEdge)

 private:
  TFT_eSPI* tft_ = nullptr;
  uint32_t lastRawMs = 0;
  uint32_t thrustStartMs = 0;
  bool prevTouching = false;
  bool prevThrust = false;
};
