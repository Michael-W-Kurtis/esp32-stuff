// Boot menu: two large touch buttons, one per game.
#pragma once
#include <Arduino.h>
#include "display.h"
#include "input.h"

enum class MenuChoice { None, Lander, Asteroids };

class Menu {
 public:
  Menu(Display& d, Input& in) : disp_(d), in_(in) {}
  void enter();            // draw the menu and arm the tap lockout
  MenuChoice tick();       // returns the tapped game, or None

 private:
  void drawButton(int y, uint16_t color, const char* label, const char* sub, bool lander);
  Display& disp_;
  Input& in_;
  uint32_t since_ = 0;
};
