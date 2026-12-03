#include "menu.h"

namespace {
constexpr int kBtnX = 20, kBtnW = 200, kBtnH = 100;
constexpr int kBtn1Y = 70, kBtn2Y = 190;
}  // namespace

void Menu::enter() {
  since_ = millis();
  TFT_eSprite& s = disp_.spr;
  s.resetViewport();
  s.fillSprite(TFT_BLACK);

  s.setTextDatum(TC_DATUM);
  s.setTextFont(2);
  s.setTextSize(2);
  s.setTextColor(TFT_WHITE);
  s.drawString("ARCADE", board::kW / 2, 14);
  s.setTextSize(1);
  s.setTextColor(TFT_LIGHTGREY);
  s.drawString("Tap a game", board::kW / 2, 48);

  drawButton(kBtn1Y, TFT_CYAN, "LUNAR LANDER", "land softly on a pad", true);
  drawButton(kBtn2Y, TFT_ORANGE, "ASTEROIDS", "blast the rocks", false);

  s.setTextFont(1);
  s.setTextColor(TFT_DARKGREY);
  s.drawString("Press MENU (top right) in a game to come back", board::kW / 2, 304);
  disp_.pushAll();
}

void Menu::drawButton(int y, uint16_t color, const char* label, const char* sub, bool lander) {
  TFT_eSprite& s = disp_.spr;
  s.drawRoundRect(kBtnX, y, kBtnW, kBtnH, 10, color);
  s.drawRoundRect(kBtnX + 1, y + 1, kBtnW - 2, kBtnH - 2, 9, color);

  // Little vector icon on the left
  const int ix = kBtnX + 34, iy = y + 40;
  if (lander) {
    s.drawLine(ix - 4, iy - 10, ix + 4, iy - 10, color);
    s.drawLine(ix + 4, iy - 10, ix + 8, iy - 5, color);
    s.drawLine(ix + 8, iy - 5, ix + 8, iy + 1, color);
    s.drawLine(ix + 8, iy + 1, ix + 4, iy + 4, color);
    s.drawLine(ix + 4, iy + 4, ix - 4, iy + 4, color);
    s.drawLine(ix - 4, iy + 4, ix - 8, iy + 1, color);
    s.drawLine(ix - 8, iy + 1, ix - 8, iy - 5, color);
    s.drawLine(ix - 8, iy - 5, ix - 4, iy - 10, color);
    s.drawLine(ix - 6, iy + 4, ix - 11, iy + 12, color);
    s.drawLine(ix + 6, iy + 4, ix + 11, iy + 12, color);
    s.drawLine(ix - 15, iy + 12, ix - 8, iy + 12, color);
    s.drawLine(ix + 8, iy + 12, ix + 15, iy + 12, color);
  } else {
    static const int8_t pts[][2] = {{-16, -4}, {-8, -14}, {2, -10}, {14, -14}, {18, -2},
                                    {10, 8},   {14, 16},  {0, 14},  {-12, 16}, {-18, 6}};
    const int n = sizeof(pts) / sizeof(pts[0]);
    for (int i = 0; i < n; ++i) {
      const int j = (i + 1) % n;
      s.drawLine(ix + pts[i][0], iy + pts[i][1], ix + pts[j][0], iy + pts[j][1], color);
    }
  }

  s.setTextDatum(ML_DATUM);
  s.setTextFont(2);
  s.setTextSize(1);
  s.setTextColor(color);
  s.drawString(label, kBtnX + 66, y + 38);
  s.setTextFont(1);
  s.setTextColor(TFT_LIGHTGREY);
  s.drawString(sub, kBtnX + 66, y + 58);
  s.setTextDatum(TL_DATUM);
}

MenuChoice Menu::tick() {
  if (!in_.pressEdge || (millis() - since_) < 500) return MenuChoice::None;
  const int x = in_.x, y = in_.y;
  if (x >= kBtnX && x < kBtnX + kBtnW) {
    if (y >= kBtn1Y && y < kBtn1Y + kBtnH) return MenuChoice::Lander;
    if (y >= kBtn2Y && y < kBtn2Y + kBtnH) return MenuChoice::Asteroids;
  }
  return MenuChoice::None;
}
