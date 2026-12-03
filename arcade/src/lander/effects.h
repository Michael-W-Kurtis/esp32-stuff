// Crash explosion: sparks plus the lander's own outline flying apart.
#pragma once
#include <Arduino.h>
#include "physics.h"

struct Spark {
  float x, y, vx, vy, life;  // life: seconds left
};

struct Debris {  // one broken hull segment
  float cx, cy, vx, vy;  // centre and velocity
  float hx, hy;          // half-vector of the segment (rotates with spin)
  float spin;            // rad/s
  float life;
};

class Explosion {
 public:
  static constexpr int kSparks = 28;
  static constexpr int kDebris = 15;  // must be >= kHullCount

  void start(const Lander& l);
  void update(float dt, const Terrain& t, float gravity);
  bool active = false;
  float age = 0;
  Spark sparks[kSparks];
  Debris debris[kDebris];
  int debrisCount = 0;
};
