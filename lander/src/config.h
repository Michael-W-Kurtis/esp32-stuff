// Central place for pins, screen layout and every gameplay tuning knob.
// Units: pixels, seconds, degrees. Screen is portrait, 240 wide x 320 tall.
//
// December 2026 playability pass (after the first on-device session):
// thrust lock removed; level 1 made easier; rotation sped up so you can
// alternate rotate and thrust on a single-touch panel. Previous values
// are noted on each changed line.
#pragma once
#include <Arduino.h>

namespace cfg {

// ---- Hardware (confirmed working by the bring-up sketch) -------------------
constexpr int kSdCsPin = 12;  // SD shares the TFT SPI bus: keep CS high.
// Marauder v4 portrait (rotation 0) touch calibration.
constexpr uint16_t kTouchCal[5] = {275, 3494, 361, 3528, 4};

// ---- Screen layout ---------------------------------------------------------
constexpr int kW = 240;
constexpr int kH = 320;
constexpr int kHudH = 48;                       // HUD: y 0..47
constexpr int kCtrlTop = 270;                   // controls: y 270..319
constexpr int kCtrlH = kH - kCtrlTop;           // 50
constexpr int kPlayTop = kHudH;                 // play field: y 48..269
constexpr int kPlayH = kCtrlTop - kPlayTop;     // 222

// ---- Touch controls --------------------------------------------------------
// The XPT2046 reports ONE touch point, so you can't hold rotate and thrust
// at the same time (two fingers read as one point between them). THRUST
// burns only while held; a quick tap is a short burn. Rotation is fast
// enough that alternating a rotate tap and a thrust tap is playable.
constexpr int kLeftBtnR = 72;      // left button  : x 0..71
constexpr int kRightBtnL = 168;    // right button : x 168..239
                                   // thrust (wider): x 72..167
constexpr int kCtrlHitSlop = 8;    // touches up to this many px above the strip count
constexpr uint32_t kTouchReleaseMs = 35;  // ride out resistive-panel dropouts
constexpr uint32_t kMinBurnVisualMs = 100; // keep the flame drawn at least this long after a short tap
constexpr uint32_t kTapLockoutMs = 700;   // ignore taps this long after a screen change

// ---- Physics ---------------------------------------------------------------
// Level-1 gravity was 14, thrust 44 (net climb 30). Rotation was 110 deg/s.
constexpr float kGravityBase = 11.0f;      // px/s^2 on level 1  (was 14)
constexpr float kGravityPerLevel = 2.0f;   // added per level
constexpr float kGravityMax = 26.0f;
constexpr float kThrustAccel = 48.0f;      // px/s^2 along the lander's "up"  (was 44)
constexpr float kRotateRate = 180.0f;      // deg/s while a rotate button is held  (was 110)
constexpr float kFuelStart = 900.0f;       // level 1 fuel
constexpr float kFuelBurnRate = 55.0f;     // fuel units per second of thrust
constexpr float kFuelMax = 1200.0f;        // cap when carrying fuel over
constexpr float kFuelRefill = 600.0f;      // fuel added at each new level
constexpr float kStartVx = 25.0f;          // random initial |vx| at most
constexpr float kMaxDt = 0.05f;            // clamp for a hitching frame

// ---- Safe-landing limits ---------------------------------------------------
// Were 30 / 20 / 12  (HUD 3.0, 2.0, 12°).
constexpr float kMaxLandVy = 40.0f;        // px/s  (HUD shows 4.0)
constexpr float kMaxLandVx = 25.0f;        // px/s  (HUD shows 2.5)
constexpr float kMaxLandAngle = 15.0f;     // degrees from upright
constexpr float kSpeedDisplayDiv = 10.0f;  // HUD shows px/s divided by this

// ---- Terrain / scoring -----------------------------------------------------
constexpr int kTerrainMinY = 182;          // highest terrain peak
constexpr int kTerrainMaxY = 262;          // lowest valley
constexpr int kPadMinY = 205;              // pad heights (leave room for labels)
constexpr int kPadMaxY = 245;
// Pad widths for x1 / x2 / x5. Were {60, 50, 42} and {48, 42, 38}.
constexpr int kPadBaseW[3] = {72, 60, 42};
constexpr int kPadMinW[3] = {56, 48, 38};
constexpr int kBaseScore = 100;            // per landing, x pad multiplier
constexpr int kFuelScoreDiv = 10;          // + fuel/10, x pad multiplier

// ---- Timing ----------------------------------------------------------------
constexpr uint32_t kMinFrameUs = 16000;    // cap at ~60 fps (usually render-bound)
constexpr uint32_t kHudIntervalMs = 80;    // HUD refresh (about 12 Hz)
constexpr float kExplosionSecs = 1.8f;     // explosion plays this long before game over
constexpr bool kPrintFps = true;           // fps + heap on the serial monitor

}  // namespace cfg
