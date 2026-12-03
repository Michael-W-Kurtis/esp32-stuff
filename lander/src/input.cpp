#include "input.h"

void Input::update(uint32_t now) {
  uint16_t tx = 0, ty = 0;
  const bool raw = tft_->getTouch(&tx, &ty);  // calibrated, rotation-aware
  if (raw) {
    x = tx;
    y = ty;
    lastRawMs = now;
    touching = true;
  } else if (touching && (now - lastRawMs) > cfg::kTouchReleaseMs) {
    touching = false;  // resistive panels drop out for a few ms: debounce release
  }

  pressEdge = touching && !prevTouching;
  prevTouching = touching;

  // Zones: the whole strip width is covered, so there are no dead gaps.
  const bool inStrip = touching && y >= (cfg::kCtrlTop - cfg::kCtrlHitSlop);
  left = inStrip && x < cfg::kLeftBtnR;
  right = inStrip && x >= cfg::kRightBtnL;
  thrust = inStrip && !left && !right;

  thrustDownEdge = thrust && !prevThrust;
  thrustUpEdge = !thrust && prevThrust;
  if (thrustDownEdge) thrustStartMs = now;
  if (thrustUpEdge) thrustHeldMs = now - thrustStartMs;
  prevThrust = thrust;
}
