#include "terrain.h"

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void Terrain::addVert(int x, int y) {
  if (vertCount < kMaxVerts) {
    vx[vertCount] = x;
    vy[vertCount] = y;
    ++vertCount;
  }
}

// Adds random vertices strictly after (xFrom,yFrom) and ends exactly at (xTo,yTo).
void Terrain::jagged(int xFrom, int yFrom, int xTo, int yTo, int rough) {
  int cx = xFrom, cy = yFrom;
  while (xTo - cx > 20) {
    int step = 8 + random(0, 13);
    if (xTo - (cx + step) < 8) break;  // keep the last segment from being a spike
    cx += step;
    cy = clampi(cy + (int)random(-rough, rough + 1), cfg::kTerrainMinY, cfg::kTerrainMaxY);
    addVert(cx, cy);
  }
  addVert(xTo, yTo);
}

void Terrain::generate(int level) {
  vertCount = 0;

  // Pads: x1 / x2 / x5. From level 3 the easy x1 pad disappears.
  static const int kBaseW[3] = {60, 50, 42};
  static const int kMinW[3] = {48, 42, 38};  // feet span 26 px, keep some slack
  static const uint8_t kMult[3] = {1, 2, 5};
  const int first = (level >= 3) ? 1 : 0;
  padCount = 3 - first;
  const int zoneW = cfg::kW / padCount;
  const int shrink = (level - 1) * 3;
  const int rough = clampi(18 + level * 3, 18, 40);

  // Random order of pad types across the screen zones.
  int order[3] = {first, first + 1, 2};
  if (first == 1) { order[0] = 1; order[1] = 2; }
  for (int i = padCount - 1; i > 0; --i) {
    int j = random(0, i + 1);
    int t = order[i]; order[i] = order[j]; order[j] = t;
  }

  for (int z = 0; z < padCount; ++z) {
    int t = order[z];
    int w = clampi(kBaseW[t] - shrink, kMinW[t], kBaseW[t]);
    int zs = z * zoneW;
    int lo = zs + 4;
    int hi = zs + zoneW - w - 4;
    if (hi < lo) hi = lo;
    Pad& p = pads[z];
    p.x0 = random(lo, hi + 1);
    p.x1 = p.x0 + w;
    p.y = random(cfg::kPadMinY, cfg::kPadMaxY + 1);
    p.mult = kMult[t];
  }

  // Walk left to right: jagged ground, then flat pad, ...
  int cy = random(cfg::kTerrainMinY + 10, cfg::kTerrainMaxY - 10);
  addVert(0, cy);
  for (int z = 0; z < padCount; ++z) {
    jagged(vx[vertCount - 1], vy[vertCount - 1], pads[z].x0, pads[z].y, rough);
    addVert(pads[z].x1, pads[z].y);
  }
  int endY = random(cfg::kTerrainMinY + 10, cfg::kTerrainMaxY - 10);
  jagged(vx[vertCount - 1], vy[vertCount - 1], cfg::kW - 1, endY, rough);

  buildHeights();

  for (int i = 0; i < kNumStars; ++i) {
    Star& s = stars[i];
    s.x = random(0, cfg::kW);
    int maxY = h_[s.x] - 8;
    if (maxY < cfg::kPlayTop + 8) maxY = cfg::kPlayTop + 8;
    s.y = random(cfg::kPlayTop + 4, maxY);
    s.bright = random(0, 3);
  }
}

void Terrain::buildHeights() {
  for (int i = 0; i + 1 < vertCount; ++i) {
    int x0 = vx[i], x1 = vx[i + 1];
    int y0 = vy[i], y1 = vy[i + 1];
    int dx = x1 - x0;
    if (dx <= 0) continue;
    for (int x = x0; x <= x1 && x < cfg::kW; ++x) {
      h_[x] = y0 + (int)(((long)(y1 - y0) * (x - x0)) / dx);
    }
  }
}

const Pad* Terrain::padUnder(int xl, int xr) const {
  for (int i = 0; i < padCount; ++i) {
    if (xl >= pads[i].x0 && xr <= pads[i].x1) return &pads[i];
  }
  return nullptr;
}
