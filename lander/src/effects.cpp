#include "effects.h"

static float frand(float lo, float hi) { return lo + (hi - lo) * (random(0, 10001) / 10000.0f); }

void Explosion::start(const Lander& l) {
  active = true;
  age = 0;
  for (int i = 0; i < kSparks; ++i) {
    float a = frand(0, 2 * PI), sp = frand(15, 110);
    sparks[i] = {l.x, l.y, cosf(a) * sp + l.vx * 0.3f, sinf(a) * sp - 25 + l.vy * 0.3f,
                 frand(0.5f, 1.6f)};
  }
  debrisCount = min(kHullCount, kDebris);
  for (int i = 0; i < debrisCount; ++i) {
    const Segment& s = kHull[i];
    float mx, my, ex, ey, ox, oy;
    landerPoint(l, (s.x0 + s.x1) * 0.5f, (s.y0 + s.y1) * 0.5f, mx, my);
    landerPoint(l, s.x0, s.y0, ex, ey);
    landerPoint(l, 0, 0, ox, oy);
    float dx = mx - ox, dy = my - oy;
    float d = sqrtf(dx * dx + dy * dy) + 0.01f;
    float sp = frand(15, 55);
    debris[i] = {mx, my, dx / d * sp + l.vx * 0.3f, dy / d * sp - 20 + l.vy * 0.3f,
                 ex - mx, ey - my, frand(-6, 6), frand(1.0f, 1.8f)};
  }
}

void Explosion::update(float dt, const Terrain& t, float gravity) {
  if (!active) return;
  age += dt;
  for (int i = 0; i < kSparks; ++i) {
    Spark& s = sparks[i];
    if (s.life <= 0) continue;
    s.life -= dt;
    s.vy += gravity * 0.6f * dt;
    s.x += s.vx * dt;
    s.y += s.vy * dt;
    if (s.y >= t.heightAt((int)s.x)) { s.y = t.heightAt((int)s.x) - 1; s.vx = s.vy = 0; }
  }
  for (int i = 0; i < debrisCount; ++i) {
    Debris& d = debris[i];
    if (d.life <= 0) continue;
    d.life -= dt;
    d.vy += gravity * dt;
    d.cx += d.vx * dt;
    d.cy += d.vy * dt;
    float ca = cosf(d.spin * dt), sa = sinf(d.spin * dt);
    float nx = d.hx * ca - d.hy * sa, ny = d.hx * sa + d.hy * ca;
    d.hx = nx; d.hy = ny;
    int gy = t.heightAt((int)d.cx);
    if (d.cy >= gy) { d.cy = gy - 1; d.vx = d.vy = d.spin = 0; }
  }
}
