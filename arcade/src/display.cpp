#include "display.h"

bool Display::begin() {
  tft.init();
  tft.setRotation(0);  // portrait, same as the bring-up test
  uint16_t cal[5];
  for (int i = 0; i < 5; ++i) cal[i] = board::kTouchCal[i];
  tft.setTouch(cal);
  tft.fillScreen(TFT_BLACK);

  spr.setColorDepth(8);
  if (!spr.createSprite(board::kW, board::kH)) return false;
  spr.fillSprite(TFT_BLACK);
  return true;
}

void Display::pushAll() { spr.pushSprite(0, 0); }

void Display::pushRect(int x, int y, int w, int h) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > board::kW) w = board::kW - x;
  if (y + h > board::kH) h = board::kH - y;
  if (w <= 0 || h <= 0) return;
  spr.pushSprite(x, y, x, y, w, h);
}

void drawMenuButton(TFT_eSprite& spr) {
  using namespace board;
  spr.drawRoundRect(kMenuBtnX, kMenuBtnY, kMenuBtnW, kMenuBtnH, 4, TFT_CYAN);
  spr.setTextFont(1);
  spr.setTextSize(1);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_CYAN);
  spr.drawString("MENU", kMenuBtnX + kMenuBtnW / 2, kMenuBtnY + kMenuBtnH / 2 + 1);
  spr.setTextFont(2);
  spr.setTextDatum(TL_DATUM);
}
