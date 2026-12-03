// Game state machine: title -> playing -> (landed -> next level | crash -> game over).
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "effects.h"
#include "../app.h"
#include "../display.h"
#include "../input.h"
#include "physics.h"
#include "render.h"
#include "terrain.h"

class Game : public App {
 public:
  Game(Display& display, Input& input);
  ~Game() override;            // closes NVS; everything else is plain members
  void tick(float dt) override;       // one frame: physics, drawing (input already updated)
  bool wantsExit() const override { return exit_; }

 private:
  enum class State { Title, Playing, Crashing, Landed, GameOver };

  void enterTitle();
  void startRun();
  void startLevel();
  void updatePlaying(float dt, uint32_t now);
  void updateCrashing(float dt, uint32_t now);
  void updatePanel(uint32_t now);   // Landed / GameOver: blink prompt, wait for tap
  void updateTitle(uint32_t now);
  void onLanded(const Touchdown& td);
  void onCrashed(const Touchdown& td);
  void showGameOver();
  bool tapped(uint32_t now) const;
  HudData makeHud() const;
  void refreshHud(uint32_t now, bool force);
  void saveHigh();

  Renderer r_;
  Input& in_;
  bool exit_ = false;
  Terrain terrain_;
  Lander lander_;
  Explosion boom_;
  Preferences prefs_;

  State state_ = State::Title;
  uint32_t stateSince_ = 0;
  int level_ = 1;
  uint32_t score_ = 0, hi_ = 0;
  float gravity_ = cfg::kGravityBase;
  float fuelMax_ = cfg::kFuelStart;
  // Last results shown on the panels
  uint32_t lastPoints_ = 0;
  uint8_t lastMult_ = 1;
  char reason_[24] = "";
  bool newHigh_ = false;

  // Draw caches
  HudData hudShown_;
  bool hudValid_ = false;
  uint32_t hudAt_ = 0;
  bool ctlLeft_ = false, ctlRight_ = false, ctlThrust_ = false;
  bool ctlValid_ = false;
  bool promptOn_ = true;
  uint32_t promptAt_ = 0;

  // Touch-strip zones for this frame (derived from the shared raw touch).
  struct Zones { bool left = false, right = false, thrust = false; } zones_;
  void updateZones();
};
