// All drawing. Everything is composed in one 8-bit (RGB332) 240x320 sprite
// (~77 KB) and only the changed rectangles are pushed to the panel, so there
// is no flicker and the SPI bus only carries what moved.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "effects.h"
#include "physics.h"
#include "terrain.h"

struct HudData {
  uint32_t score = 0, hi = 0;
  int level = 1;
  int fuel = 0, fuelMax = 1;
  int alt = 0;
  int hs10 = 0, vs10 = 0;  // horizontal / vertical speed x10 (px/s / kSpeedDisplayDiv)
  int angle = 0;           // degrees
  bool operator==(const HudData& o) const {
    return score == o.score && hi == o.hi && level == o.level && fuel == o.fuel &&
           fuelMax == o.fuelMax && alt == o.alt && hs10 == o.hs10 && vs10 == o.vs10 &&
           angle == o.angle;
  }
};

struct Rect {
  int16_t x0 = 0, y0 = 0, x1 = -1, y1 = -1;  // inclusive; empty when x1 < x0
  bool empty() const { return x1 < x0 || y1 < y0; }
  void add(int x, int y) {
    if (empty()) { x0 = x1 = x; y0 = y1 = y; return; }
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
  }
  void add(const Rect& r) { if (!r.empty()) { add(r.x0, r.y0); add(r.x1, r.y1); } }
};

class Renderer {
 public:
  bool begin();  // false if the sprite could not be allocated
  TFT_eSPI& tft() { return tft_; }

  // --- Play field (y 48..269), redrawn into the sprite every frame ----------
  void beginWorld();
  void drawTerrain(const Terrain& t);
  void drawLander(const Lander& l);                 // includes the flame
  void drawExplosion(const Explosion& e);
  void endWorld();   // pushes union(previous, current) dynamic bounds only

  // --- HUD + controls (drawn only when they change) -------------------------
  void drawHud(const HudData& h);
  void drawControls(bool left, bool right, bool thrust, bool locked);

  // --- Full-screen pages ----------------------------------------------------
  void drawTitle(const Terrain& demo, uint32_t hi);
  void drawPanel(uint16_t accent, const char* title, const char* l1, const char* l2,
                 const char* l3);
  void drawPrompt(const char* text, int y, bool visible);  // blinking text in the panel

  void pushAll();
  void pushRect(int x, int y, int w, int h);
  void resetDirty() { prev_ = Rect(); cur_ = Rect(); }

 private:
  void line(int x0, int y0, int x1, int y1, uint16_t c);
  void drawButtonBox(int x, int y, int w, int h, uint16_t color, bool filled);

  TFT_eSPI tft_;
  TFT_eSprite spr_{&tft_};
  Rect cur_, prev_;
};
