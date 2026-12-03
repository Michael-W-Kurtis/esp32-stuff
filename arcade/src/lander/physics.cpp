#include "physics.h"

const Segment kHull[] = {
    // cabin (octagon)
    {-4, -10, 4, -10}, {4, -10, 8, -5}, {8, -5, 8, 1}, {8, 1, 4, 4},
    {4, 4, -4, 4}, {-4, 4, -8, 1}, {-8, 1, -8, -5}, {-8, -5, -4, -10},
    // legs and feet
    {-6, 4, -10, 10}, {-13, 10, -7, 10}, {6, 4, 10, 10}, {7, 10, 13, 10},
    // engine bell
    {-3, 4, -4, 7}, {-4, 7, 4, 7}, {4, 7, 3, 4},
};
const int kHullCount = sizeof(kHull) / sizeof(kHull[0]);

// Points tested against the ground. The first two are the outer feet.
static const int8_t kContact[][2] = {
    {-13, 10}, {13, 10}, {-7, 10}, {7, 10},
    {-8, -5},  {8, -5},  {-8, 1},  {8, 1},
    {-4, -10}, {4, -10}, {-4, 7},  {4, 7},
};
static const int kContactCount = sizeof(kContact) / sizeof(kContact[0]);

float gravityForLevel(int level) {
  float g = cfg::kGravityBase + cfg::kGravityPerLevel * (level - 1);
  return g > cfg::kGravityMax ? cfg::kGravityMax : g;
}

static float wrap180(float a) {
  while (a > 180.0f) a -= 360.0f;
  while (a < -180.0f) a += 360.0f;
  return a;
}

void stepFlight(Lander& l, const Controls& c, float gravity, float dt) {
  if (c.left && !c.right) l.angle -= cfg::kRotateRate * dt;
  if (c.right && !c.left) l.angle += cfg::kRotateRate * dt;
  l.angle = wrap180(l.angle);

  float ax = 0.0f, ay = gravity;
  l.burning = c.thrust && l.fuel > 0.0f;
  if (l.burning) {
    const float a = l.angle * (PI / 180.0f);
    ax += sinf(a) * cfg::kThrustAccel;   // "up" of the lander, rotated
    ay -= cosf(a) * cfg::kThrustAccel;
    l.fuel -= cfg::kFuelBurnRate * dt;
    if (l.fuel < 0.0f) l.fuel = 0.0f;
    // A 1-2 frame tap would otherwise flash the flame for one frame.
    l.flameLeft = cfg::kMinBurnVisualMs * 0.001f;
  } else if (l.flameLeft > 0.0f) {
    l.flameLeft -= dt;
    if (l.flameLeft < 0.0f) l.flameLeft = 0.0f;
  }

  l.vx += ax * dt;
  l.vy += ay * dt;
  l.x += l.vx * dt;
  l.y += l.vy * dt;

  // Soft side walls: stop at the edge instead of leaving the screen.
  if (l.x < 14.0f) { l.x = 14.0f; if (l.vx < 0) l.vx = 0; }
  if (l.x > cfg::kW - 14.0f) { l.x = cfg::kW - 14.0f; if (l.vx > 0) l.vx = 0; }
  // Soft ceiling just under the HUD (flame can point up when upside down).
  const float ceiling = cfg::kPlayTop + 12.0f;
  if (l.y < ceiling) { l.y = ceiling; if (l.vy < 0) l.vy = 0; }
}

int altitude(const Lander& l, const Terrain& t) {
  int a = t.heightAt((int)l.x) - (int)(l.y + kFootY);
  return a < 0 ? 0 : a;
}

Touchdown checkTouchdown(Lander& l, const Terrain& t) {
  Touchdown td;
  float wx[kContactCount], wy[kContactCount];
  for (int i = 0; i < kContactCount; ++i) {
    landerPoint(l, kContact[i][0], kContact[i][1], wx[i], wy[i]);
    if (wy[i] >= t.heightAt((int)lroundf(wx[i]))) td.contact = true;
  }
  if (!td.contact) return td;

  td.pad = t.padUnder((int)lroundf(min(wx[0], wx[1])), (int)lroundf(max(wx[0], wx[1])));
  if (!td.pad) {
    td.reason = "NOT ON A PAD";
  } else if (fabsf(l.angle) > cfg::kMaxLandAngle) {
    td.reason = "NOT UPRIGHT";
  } else if (l.vy > cfg::kMaxLandVy) {
    td.reason = "TOO FAST DOWN";
  } else if (fabsf(l.vx) > cfg::kMaxLandVx) {
    td.reason = "TOO FAST SIDEWAYS";
  } else {
    td.success = true;
    l.angle = 0;
    l.vx = l.vy = 0;
    l.y = td.pad->y - kFootY;
    l.burning = false;
    l.flameLeft = 0;
  }
  return td;
}
