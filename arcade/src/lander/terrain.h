// Jagged random terrain with flat, score-multiplier landing pads.
#pragma once
#include <Arduino.h>
#include "config.h"

struct Pad {
  int16_t x0, x1, y;  // flat segment from (x0,y) to (x1,y)
  uint8_t mult;       // score multiplier
};

struct Star {
  int16_t x, y;
  uint8_t bright;  // 0..2
};

class Terrain {
 public:
  static constexpr int kMaxVerts = 72;
  static constexpr int kMaxPads = 3;
  static constexpr int kNumStars = 36;

  // Builds new terrain for `level` (pads shrink and get fewer as levels rise).
  void generate(int level);

  // Terrain surface y at column x (clamped to the screen).
  int heightAt(int x) const {
    if (x < 0) x = 0;
    if (x >= cfg::kW) x = cfg::kW - 1;
    return h_[x];
  }

  // Pad that fully contains [xl, xr], or nullptr.
  const Pad* padUnder(int xl, int xr) const;

  int vertCount = 0;
  int16_t vx[kMaxVerts];
  int16_t vy[kMaxVerts];
  int padCount = 0;
  Pad pads[kMaxPads];
  Star stars[kNumStars];

 private:
  void addVert(int x, int y);
  void jagged(int xFrom, int yFrom, int xTo, int yTo, int rough);
  void buildHeights();
  int16_t h_[cfg::kW];
};
