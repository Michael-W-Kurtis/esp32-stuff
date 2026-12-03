#include "input.h"

void Input::update(uint32_t now) {
  uint16_t tx = 0, ty = 0;
  const bool raw = tft_->getTouch(&tx, &ty);  // calibrated, rotation-aware
  if (raw) {
    x = tx;
    y = ty;
    lastRawMs = now;
    touching = true;
  } else if (touching && (now - lastRawMs) > board::kTouchReleaseMs) {
    touching = false;  // resistive panels drop out for a few ms: debounce release
  }
  pressEdge = touching && !prevTouching;
  prevTouching = touching;
}
