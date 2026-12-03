#include "render.h"

namespace {
constexpr uint16_t kTerrainColor = TFT_LIGHTGREY;
constexpr uint16_t kPadColors[] = {TFT_GREEN, TFT_GREEN, TFT_CYAN, TFT_YELLOW, TFT_YELLOW, TFT_MAGENTA};
// Button boxes (inside the 50 px strip, 4 px margins).
constexpr int kBtnY = cfg::kCtrlTop + 4;
constexpr int kBtnH = cfg::kCtrlH - 8;
}  // namespace

bool Renderer::begin() {
  tft_.init();
  tft_.setRotation(0);  // portrait, same as the bring-up test
  uint16_t cal[5];
  for (int i = 0; i < 5; ++i) cal[i] = cfg::kTouchCal[i];
  tft_.setTouch(cal);
  tft_.fillScreen(TFT_BLACK);

  spr_.setColorDepth(8);
  if (!spr_.createSprite(cfg::kW, cfg::kH)) return false;
  spr_.fillSprite(TFT_BLACK);
  return true;
}

void Renderer::line(int x0, int y0, int x1, int y1, uint16_t c) {
  spr_.drawLine(x0, y0, x1, y1, c);
  cur_.add(x0, y0);
  cur_.add(x1, y1);
}

// ---------------------------------------------------------------- play field

void Renderer::beginWorld() {
  spr_.resetViewport();
  // Clip all world drawing to the play field (absolute coordinates kept).
  spr_.setViewport(0, cfg::kPlayTop, cfg::kW, cfg::kPlayH, false);
  spr_.fillRect(0, cfg::kPlayTop, cfg::kW, cfg::kPlayH, TFT_BLACK);
}

void Renderer::drawTerrain(const Terrain& t) {
  static const uint16_t starColors[3] = {TFT_DARKGREY, TFT_LIGHTGREY, TFT_WHITE};
  for (int i = 0; i < Terrain::kNumStars; ++i)
    spr_.drawPixel(t.stars[i].x, t.stars[i].y, starColors[t.stars[i].bright]);

  for (int i = 0; i + 1 < t.vertCount; ++i)
    spr_.drawLine(t.vx[i], t.vy[i], t.vx[i + 1], t.vy[i + 1], kTerrainColor);

  spr_.setTextFont(1);
  spr_.setTextSize(1);
  spr_.setTextDatum(TC_DATUM);
  char buf[6];
  for (int i = 0; i < t.padCount; ++i) {
    const Pad& p = t.pads[i];
    uint16_t c = kPadColors[p.mult < 6 ? p.mult : 5];
    spr_.drawFastHLine(p.x0, p.y, p.x1 - p.x0 + 1, c);
    spr_.drawFastHLine(p.x0, p.y + 1, p.x1 - p.x0 + 1, c);
    spr_.drawFastVLine(p.x0, p.y - 4, 5, c);
    spr_.drawFastVLine(p.x1, p.y - 4, 5, c);
    snprintf(buf, sizeof(buf), "x%u", p.mult);
    spr_.setTextColor(c);
    spr_.drawString(buf, (p.x0 + p.x1) / 2, p.y + 6);
  }
}

void Renderer::drawLander(const Lander& l) {
  for (int i = 0; i < kHullCount; ++i) {
    float ax, ay, bx, by;
    landerPoint(l, kHull[i].x0, kHull[i].y0, ax, ay);
    landerPoint(l, kHull[i].x1, kHull[i].y1, bx, by);
    line(lroundf(ax), lroundf(ay), lroundf(bx), lroundf(by), TFT_WHITE);
  }
  if (l.burning) {  // flickering flame out of the engine bell
    const float len = 9.0f + random(0, 9);
    float ax, ay, bx, by, tx, ty, mx, my;
    landerPoint(l, -3, 8, ax, ay);
    landerPoint(l, 3, 8, bx, by);
    landerPoint(l, 0, 8 + len, tx, ty);
    landerPoint(l, 0, 8 + len * 0.55f, mx, my);
    line(lroundf(ax), lroundf(ay), lroundf(tx), lroundf(ty), TFT_ORANGE);
    line(lroundf(bx), lroundf(by), lroundf(tx), lroundf(ty), TFT_ORANGE);
    line(lroundf((ax + bx) / 2), lroundf((ay + by) / 2), lroundf(mx), lroundf(my), TFT_YELLOW);
  }
}

void Renderer::drawExplosion(const Explosion& e) {
  for (int i = 0; i < Explosion::kSparks; ++i) {
    const Spark& s = e.sparks[i];
    if (s.life <= 0) continue;
    int x = lroundf(s.x), y = lroundf(s.y);
    uint16_t c = s.life > 1.0f ? TFT_YELLOW : (s.life > 0.5f ? TFT_ORANGE : TFT_RED);
    spr_.fillRect(x, y, 2, 2, c);
    cur_.add(x, y);
    cur_.add(x + 1, y + 1);
  }
  for (int i = 0; i < e.debrisCount; ++i) {
    const Debris& d = e.debris[i];
    if (d.life <= 0) continue;
    line(lroundf(d.cx - d.hx), lroundf(d.cy - d.hy), lroundf(d.cx + d.hx), lroundf(d.cy + d.hy),
         d.life > 0.4f ? TFT_WHITE : TFT_DARKGREY);
  }
}

void Renderer::endWorld() {
  spr_.resetViewport();
  Rect r = cur_;
  r.add(prev_);
  prev_ = cur_;
  cur_ = Rect();
  if (r.empty()) return;
  int x0 = max(0, r.x0 - 2), x1 = min(cfg::kW - 1, r.x1 + 2);
  int y0 = max((int)cfg::kPlayTop, r.y0 - 2), y1 = min(cfg::kCtrlTop - 1, r.y1 + 2);
  if (x1 >= x0 && y1 >= y0) pushRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

// ---------------------------------------------------------------- HUD

void Renderer::drawHud(const HudData& h) {
  spr_.resetViewport();
  spr_.fillRect(0, 0, cfg::kW, cfg::kHudH, TFT_BLACK);
  spr_.drawFastHLine(0, cfg::kHudH - 1, cfg::kW, TFT_DARKGREY);
  spr_.setTextFont(2);
  spr_.setTextSize(1);
  char buf[24];

  // Row 1: score / level / high score
  spr_.setTextColor(TFT_WHITE);
  spr_.setTextDatum(TL_DATUM);
  snprintf(buf, sizeof(buf), "SCORE %u", (unsigned)h.score);
  spr_.drawString(buf, 4, 1);
  spr_.setTextDatum(TC_DATUM);
  snprintf(buf, sizeof(buf), "LV %d", h.level);
  spr_.drawString(buf, 122, 1);
  spr_.setTextDatum(TR_DATUM);
  spr_.setTextColor(TFT_YELLOW);
  snprintf(buf, sizeof(buf), "HI %u", (unsigned)h.hi);
  spr_.drawString(buf, cfg::kW - 4, 1);

  // Row 2: fuel number + bar, altitude
  spr_.setTextDatum(TL_DATUM);
  spr_.setTextColor(h.fuel < 150 ? TFT_RED : TFT_WHITE);
  snprintf(buf, sizeof(buf), "FUEL %d", h.fuel);
  spr_.drawString(buf, 4, 16);
  spr_.setTextColor(TFT_WHITE);
  snprintf(buf, sizeof(buf), "ALT %d", h.alt);
  spr_.drawString(buf, 94, 16);
  const int bx = 164, bw = cfg::kW - 4 - bx;
  spr_.drawRect(bx, 19, bw, 10, TFT_DARKGREY);
  int fill = (int)((long)(bw - 2) * h.fuel / (h.fuelMax > 0 ? h.fuelMax : 1));
  if (fill > bw - 2) fill = bw - 2;
  if (fill > 0) spr_.fillRect(bx + 1, 20, fill, 8, h.fuel < 150 ? TFT_RED : TFT_GREEN);

  // Row 3: horizontal speed, vertical speed, angle. Green = safe, red = too fast.
  const int hsLim = (int)(cfg::kMaxLandVx / cfg::kSpeedDisplayDiv * 10 + 0.5f);
  const int vsLim = (int)(cfg::kMaxLandVy / cfg::kSpeedDisplayDiv * 10 + 0.5f);
  const bool hsBad = abs(h.hs10) > hsLim;
  const bool vsBad = h.vs10 > vsLim;
  const bool angBad = abs(h.angle) > (int)cfg::kMaxLandAngle;
  spr_.setTextColor(hsBad ? TFT_RED : TFT_GREEN);
  snprintf(buf, sizeof(buf), "HS %d.%d", h.hs10 / 10, abs(h.hs10) % 10);
  if (h.hs10 < 0 && h.hs10 > -10) snprintf(buf, sizeof(buf), "HS -0.%d", abs(h.hs10) % 10);
  spr_.drawString(buf, 4, 31);
  spr_.setTextColor(vsBad ? TFT_RED : TFT_GREEN);
  snprintf(buf, sizeof(buf), "VS %d.%d", h.vs10 / 10, abs(h.vs10) % 10);
  if (h.vs10 < 0 && h.vs10 > -10) snprintf(buf, sizeof(buf), "VS -0.%d", abs(h.vs10) % 10);
  spr_.drawString(buf, 84, 31);
  spr_.setTextColor(angBad ? TFT_RED : TFT_GREEN);
  snprintf(buf, sizeof(buf), "ANG %d", h.angle);
  spr_.drawString(buf, 164, 31);

  pushRect(0, 0, cfg::kW, cfg::kHudH);
}

// ---------------------------------------------------------------- controls

void Renderer::drawButtonBox(int x, int y, int w, int h, uint16_t color, bool filled) {
  if (filled) spr_.fillRoundRect(x, y, w, h, 6, color);
  else spr_.drawRoundRect(x, y, w, h, 6, color);
}

void Renderer::drawControls(bool left, bool right, bool thrust, bool locked) {
  spr_.resetViewport();
  spr_.fillRect(0, cfg::kCtrlTop, cfg::kW, cfg::kCtrlH, TFT_BLACK);
  spr_.drawFastHLine(0, cfg::kCtrlTop, cfg::kW, TFT_DARKGREY);

  const int lx = 4, lw = cfg::kLeftBtnR - 8;                    // 4..67
  const int rx = cfg::kRightBtnL + 4, rw = cfg::kW - rx - 4;    // 172..235
  const int tx = cfg::kLeftBtnR + 4, tw = cfg::kRightBtnL - tx - 4;  // 76..163
  const int cy = kBtnY + kBtnH / 2;

  drawButtonBox(lx, kBtnY, lw, kBtnH, TFT_CYAN, left);
  drawButtonBox(rx, kBtnY, rw, kBtnH, TFT_CYAN, right);
  const uint16_t arrow = (left ? TFT_BLACK : TFT_CYAN);
  spr_.fillTriangle(lx + lw / 2 - 11, cy, lx + lw / 2 + 9, cy - 12, lx + lw / 2 + 9, cy + 12, arrow);
  const uint16_t arrowR = (right ? TFT_BLACK : TFT_CYAN);
  spr_.fillTriangle(rx + rw / 2 + 11, cy, rx + rw / 2 - 9, cy - 12, rx + rw / 2 - 9, cy + 12, arrowR);

  const bool lit = thrust || locked;
  drawButtonBox(tx, kBtnY, tw, kBtnH, TFT_ORANGE, lit);
  spr_.setTextColor(lit ? TFT_BLACK : TFT_ORANGE);
  spr_.setTextDatum(TC_DATUM);
  spr_.setTextFont(2);
  spr_.setTextSize(1);
  spr_.drawString("THRUST", tx + tw / 2, kBtnY + 5);
  spr_.setTextFont(1);
  if (cfg::kEnableThrustLock)
    spr_.drawString(locked ? "LOCKED - TAP" : "TAP = LOCK", tx + tw / 2, kBtnY + 27);

  pushRect(0, cfg::kCtrlTop, cfg::kW, cfg::kCtrlH);
}

// ---------------------------------------------------------------- pages

void Renderer::drawTitle(const Terrain& demo, uint32_t hi) {
  spr_.resetViewport();
  spr_.fillSprite(TFT_BLACK);
  // Background scenery: reuse the terrain drawer (clipped to full screen here).
  drawTerrain(demo);

  spr_.setTextDatum(TC_DATUM);
  spr_.setTextFont(2);
  spr_.setTextSize(3);
  spr_.setTextColor(TFT_WHITE);
  spr_.drawString("LUNAR", cfg::kW / 2, 14);
  spr_.setTextColor(TFT_CYAN);
  spr_.drawString("LANDER", cfg::kW / 2, 62);

  spr_.setTextSize(1);
  spr_.setTextColor(TFT_YELLOW);
  char buf[32];
  snprintf(buf, sizeof(buf), "HIGH SCORE %u", (unsigned)hi);
  spr_.drawString(buf, cfg::kW / 2, 118);

  Lander l;
  l.x = cfg::kW / 2;
  l.y = 150;
  l.burning = true;
  drawLander(l);
  cur_ = Rect();

  spr_.setTextFont(1);
  spr_.setTextColor(TFT_LIGHTGREY);
  spr_.drawString("Hold < > to rotate, THRUST to burn.", cfg::kW / 2, 297);
  spr_.drawString("Tap THRUST once to lock the burn on.", cfg::kW / 2, 308);
  pushAll();
  resetDirty();
}

void Renderer::drawPanel(uint16_t accent, const char* title, const char* l1, const char* l2,
                         const char* l3) {
  spr_.resetViewport();
  const int px = 16, py = 80, pw = cfg::kW - 32, ph = 150;
  spr_.fillRoundRect(px, py, pw, ph, 8, TFT_BLACK);
  spr_.drawRoundRect(px, py, pw, ph, 8, accent);
  spr_.setTextDatum(TC_DATUM);
  spr_.setTextFont(2);
  spr_.setTextSize(2);
  spr_.setTextColor(accent);
  spr_.drawString(title, cfg::kW / 2, py + 10);
  spr_.setTextSize(1);
  spr_.setTextColor(TFT_WHITE);
  if (l1) spr_.drawString(l1, cfg::kW / 2, py + 52);
  if (l2) spr_.drawString(l2, cfg::kW / 2, py + 72);
  if (l3) spr_.drawString(l3, cfg::kW / 2, py + 92);
  pushRect(px, py, pw, ph);
}

void Renderer::drawPrompt(const char* text, int y, bool visible) {
  spr_.resetViewport();
  spr_.fillRect(20, y, cfg::kW - 40, 18, TFT_BLACK);
  if (visible) {
    spr_.setTextDatum(TC_DATUM);
    spr_.setTextFont(2);
    spr_.setTextSize(1);
    spr_.setTextColor(TFT_YELLOW);
    spr_.drawString(text, cfg::kW / 2, y);
  }
  pushRect(20, y, cfg::kW - 40, 18);
}

// ---------------------------------------------------------------- pushing

void Renderer::pushAll() { spr_.pushSprite(0, 0); }

void Renderer::pushRect(int x, int y, int w, int h) {
  if (w <= 0 || h <= 0) return;
  spr_.pushSprite(x, y, x, y, w, h);
}
