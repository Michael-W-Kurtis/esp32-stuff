// Shared display: one TFT_eSPI and ONE 8-bit (RGB332) 240x320 sprite (~77 KB),
// allocated once at boot and shared by the menu and every game. Games compose
// into the sprite and push only the rectangles that changed.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "board.h"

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
  bool touches(const Rect& r, int slack = 0) const {
    return !(r.x0 > x1 + slack || r.x1 < x0 - slack || r.y0 > y1 + slack || r.y1 < y0 - slack);
  }
};

class Display {
 public:
  bool begin();  // tft init, rotation 0, touch calibration, sprite allocation
  void pushAll();
  void pushRect(int x, int y, int w, int h);
  void pushRect(const Rect& r) { pushRect(r.x0, r.y0, r.x1 - r.x0 + 1, r.y1 - r.y0 + 1); }

  TFT_eSPI tft;
  TFT_eSprite spr{&tft};
};

// Small cyan "MENU" button in the top-right corner (HUD / title pages).
void drawMenuButton(TFT_eSprite& spr);
