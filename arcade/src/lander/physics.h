// Lander state, flight physics, hull geometry and touchdown rules.
#pragma once
#include <Arduino.h>
#include "config.h"
#include "terrain.h"

struct Lander {
  float x = 120, y = 80;     // centre of the hull, pixels (y grows downward)
  float vx = 0, vy = 0;      // px/s
  float angle = 0;           // degrees, 0 = upright, + = clockwise on screen
  float fuel = cfg::kFuelStart;
  bool burning = false;      // true during a frame in which thrust was applied
  float flameLeft = 0;       // seconds of flame still drawn after a short burn
};

struct Controls {
  bool left = false, right = false, thrust = false;
};

// Hull outline in local coordinates (0,0 = centre, -y = up, nozzle at +y).
struct Segment { int8_t x0, y0, x1, y1; };
extern const Segment kHull[];
extern const int kHullCount;

constexpr int kFootY = 10;  // local y of the landing-foot soles

// Local -> world transform for a lander pose.
inline void landerPoint(const Lander& l, float lx, float ly, float& wx, float& wy) {
  const float a = l.angle * (PI / 180.0f);
  const float s = sinf(a), c = cosf(a);
  wx = l.x + lx * c - ly * s;
  wy = l.y + lx * s + ly * c;
}

float gravityForLevel(int level);
void stepFlight(Lander& l, const Controls& c, float gravity, float dt);

// Height of the foot soles above the ground directly below the lander (>= 0).
int altitude(const Lander& l, const Terrain& t);

struct Touchdown {
  bool contact = false;          // hull touched the ground
  bool success = false;          // a safe landing on a pad
  const Pad* pad = nullptr;
  const char* reason = "";       // why it crashed
};

// Tests for ground contact. On success the lander is snapped upright on the pad.
Touchdown checkTouchdown(Lander& l, const Terrain& t);
