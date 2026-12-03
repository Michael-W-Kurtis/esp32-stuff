// Interface every game implements so the menu can start, run and free it.
#pragma once
#include <Arduino.h>

class App {
 public:
  virtual ~App() {}                 // free all game resources here
  virtual void tick(float dt) = 0;  // one frame (input was already updated)
  virtual bool wantsExit() const = 0;  // true -> return to the menu
};
