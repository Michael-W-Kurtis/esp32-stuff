// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: replaces MultiArcade's general/config.h (pins and colours for its own
// 160x128 console). Only the field geometry, colours and tuning live here now.
#pragma once
#include <Arduino.h>
#include <math.h>
#include "../board.h"

namespace ast {

inline float degreesToRadians(float d) { return d * (float)M_PI / 180.0f; }
inline float radiansToDegrees(float r) { return r * 180.0f / (float)M_PI; }

// ---- Layout (portrait 240x320) --------------------------------------------
constexpr int kHudH = 24;                      // HUD band: y 0..23
constexpr int kFieldTop = 24;                  // play field: y 24..269
constexpr int kFieldW = board::kW;             // 240
constexpr int kFieldH = 246;                   // 24 + 246 = 270
constexpr int kStripTop = 270;                 // control strip: y 270..319
constexpr int kStripH = board::kH - kStripTop;
constexpr int kStripHitSlop = 8;

// ---- Colours ---------------------------------------------------------------
constexpr uint16_t kBg = TFT_BLACK;
constexpr uint16_t kFg = TFT_WHITE;

// ---- Port tuning (the original game values are noted) -----------------------
constexpr float kGfxScale = 1.2f;       // all outlines (original 1.0): bigger screen
constexpr float kShipScale = 1.6f;      // extra for the ship (original 1.0)
constexpr float kShipAccel = 50.0f;     // px/s^2, original value
constexpr float kShipRotateRate = 200.0f;  // deg/s while a rotate button is held (original: 10 deg per encoder click)
constexpr float kShipMaxSpeed = 110.0f; // px/s (original had no cap)
constexpr float kReload = 0.3f;         // seconds between shots, original value
constexpr bool kAutoFireWhileRotating = true;  // see README: single-touch panel
constexpr float kRespawnDelay = 3.0f;   // seconds, original value
constexpr int kStartLives = 3;          // original value
constexpr float kMaxDt = 0.05f;

}  // namespace ast
