#include "game.h"

Game::Game(Display& display, Input& input) : r_(display), in_(input) {
  prefs_.begin("lander", false);
  hi_ = prefs_.getUInt("hi", 0);
  enterTitle();
}

Game::~Game() { prefs_.end(); }

void Game::saveHigh() { prefs_.putUInt("hi", hi_); }

// ------------------------------------------------------------------ states

void Game::enterTitle() {
  state_ = State::Title;
  stateSince_ = millis();
  terrain_.generate(1);  // backdrop only
  r_.drawTitle(terrain_, hi_);
  promptOn_ = true;
  promptAt_ = millis();
  r_.drawPrompt("TAP TO START", 270, true);
}

void Game::startRun() {
  level_ = 1;
  score_ = 0;
  lander_.fuel = cfg::kFuelStart;
  newHigh_ = false;
  startLevel();
}

void Game::startLevel() {
  terrain_.generate(level_);
  gravity_ = gravityForLevel(level_);

  const float fuel = lander_.fuel;  // carried over from the previous level / start value
  lander_ = Lander();
  lander_.x = random(50, cfg::kW - 50);
  lander_.y = cfg::kPlayTop + 34;
  lander_.vx = random(-(int)cfg::kStartVx, (int)cfg::kStartVx + 1);
  lander_.vy = random(0, 10);
  lander_.fuel = fuel;
  fuelMax_ = max(fuel, cfg::kFuelStart);
  boom_.active = false;

  state_ = State::Playing;
  stateSince_ = millis();
  hudValid_ = false;
  ctlValid_ = false;

  // Static first frame, then push the whole screen once.
  r_.beginWorld();
  r_.drawTerrain(terrain_);
  r_.drawLander(lander_);
  r_.endWorld();
  refreshHud(millis(), true);
  r_.drawControls(false, false, false);
  ctlValid_ = true;
  r_.pushAll();
  r_.resetDirty();
}

HudData Game::makeHud() const {
  HudData h;
  h.score = score_;
  h.hi = hi_;
  h.level = level_;
  h.fuel = (int)lander_.fuel;
  h.fuelMax = (int)fuelMax_;
  h.alt = altitude(lander_, terrain_);
  h.hs10 = (int)lroundf(lander_.vx / cfg::kSpeedDisplayDiv * 10.0f);
  h.vs10 = (int)lroundf(lander_.vy / cfg::kSpeedDisplayDiv * 10.0f);
  h.angle = (int)lroundf(lander_.angle);
  return h;
}

void Game::refreshHud(uint32_t now, bool force) {
  if (!force && now - hudAt_ < cfg::kHudIntervalMs) return;
  hudAt_ = now;
  HudData h = makeHud();
  if (hudValid_ && h == hudShown_) return;
  r_.drawHud(h);
  hudShown_ = h;
  hudValid_ = true;
}

bool Game::tapped(uint32_t now) const {
  return in_.pressEdge && (now - stateSince_) > cfg::kTapLockoutMs;
}

void Game::tick(float dt) {
  const uint32_t now = millis();

  // MENU button (top-right corner) leaves to the arcade menu from any screen.
  if (in_.menuPressed()) {
    exit_ = true;
    return;
  }
  updateZones();

  switch (state_) {
    case State::Title: updateTitle(now); break;
    case State::Playing: updatePlaying(dt, now); break;
    case State::Crashing: updateCrashing(dt, now); break;
    case State::Landed:
    case State::GameOver: updatePanel(now); break;
  }
}

// Bottom strip: left | THRUST (wider) | right. Same zones as before the menu existed.
void Game::updateZones() {
  const bool inStrip = in_.touching && in_.y >= (cfg::kCtrlTop - cfg::kCtrlHitSlop);
  zones_.left = inStrip && in_.x < cfg::kLeftBtnR;
  zones_.right = inStrip && in_.x >= cfg::kRightBtnL;
  zones_.thrust = inStrip && !zones_.left && !zones_.right;
}

void Game::updateTitle(uint32_t now) {
  if (now - promptAt_ > 500) {
    promptAt_ = now;
    promptOn_ = !promptOn_;
    r_.drawPrompt("TAP TO START", 270, promptOn_);
  }
  if (tapped(now)) startRun();
}

void Game::updatePlaying(float dt, uint32_t now) {
  if (dt > cfg::kMaxDt) dt = cfg::kMaxDt;

  // THRUST burns only while the button is held. A very short tap still
  // produces a brief burn (the 35 ms release debounce) and a visible puff
  // (kMinBurnVisualMs). There is no thrust lock: the panel is single-touch,
  // so rotate and burn by alternating taps.
  Controls c;
  c.left = zones_.left;
  c.right = zones_.right;
  c.thrust = zones_.thrust;

  stepFlight(lander_, c, gravity_, dt);
  Touchdown td = checkTouchdown(lander_, terrain_);

  // --- draw play field ------------------------------------------------------
  r_.beginWorld();
  r_.drawTerrain(terrain_);
  r_.drawLander(lander_);
  r_.endWorld();
  refreshHud(now, false);

  if (!ctlValid_ || ctlLeft_ != c.left || ctlRight_ != c.right || ctlThrust_ != c.thrust) {
    ctlLeft_ = c.left;
    ctlRight_ = c.right;
    ctlThrust_ = c.thrust;
    ctlValid_ = true;
    r_.drawControls(ctlLeft_, ctlRight_, ctlThrust_);
  }

  if (td.contact) {
    if (td.success) onLanded(td);
    else onCrashed(td);
  }
}

void Game::onLanded(const Touchdown& td) {
  lastMult_ = td.pad->mult;
  lastPoints_ = (cfg::kBaseScore + (uint32_t)lander_.fuel / cfg::kFuelScoreDiv) * lastMult_;
  score_ += lastPoints_;
  if (score_ > hi_) {
    hi_ = score_;
    newHigh_ = true;
    saveHigh();
  }
  state_ = State::Landed;
  stateSince_ = millis();

  // Redraw the settled lander and show the HUD with the new score.
  r_.beginWorld();
  r_.drawTerrain(terrain_);
  r_.drawLander(lander_);
  r_.endWorld();
  refreshHud(millis(), true);
  r_.drawControls(false, false, false);

  char l1[24], l2[24], l3[24];
  snprintf(l1, sizeof(l1), "PAD x%u", lastMult_);
  snprintf(l2, sizeof(l2), "+%u POINTS", (unsigned)lastPoints_);
  snprintf(l3, sizeof(l3), newHigh_ ? "NEW HIGH SCORE!" : "FUEL LEFT %d", (int)lander_.fuel);
  r_.drawPanel(TFT_GREEN, "LANDED!", l1, l2, l3);
  promptOn_ = true;
  promptAt_ = millis();
  char p[20];
  snprintf(p, sizeof(p), "TAP: LEVEL %d", level_ + 1);
  r_.drawPrompt(p, 80 + 150 - 26, true);
}

void Game::onCrashed(const Touchdown& td) {
  strncpy(reason_, td.reason, sizeof(reason_) - 1);
  reason_[sizeof(reason_) - 1] = 0;
  boom_.start(lander_);
  state_ = State::Crashing;
  stateSince_ = millis();
}

void Game::updateCrashing(float dt, uint32_t now) {
  if (dt > cfg::kMaxDt) dt = cfg::kMaxDt;
  boom_.update(dt, terrain_, gravity_);
  r_.beginWorld();
  r_.drawTerrain(terrain_);
  r_.drawExplosion(boom_);
  r_.endWorld();
  refreshHud(now, false);
  if (boom_.age >= cfg::kExplosionSecs) showGameOver();
}

void Game::showGameOver() {
  state_ = State::GameOver;
  stateSince_ = millis();
  if (score_ > hi_) {
    hi_ = score_;
    newHigh_ = true;
  }
  if (newHigh_) saveHigh();
  r_.resetDirty();

  char l2[28], l3[28];
  snprintf(l2, sizeof(l2), "SCORE %u", (unsigned)score_);
  if (newHigh_) snprintf(l3, sizeof(l3), "NEW HIGH SCORE!");
  else snprintf(l3, sizeof(l3), "HIGH %u", (unsigned)hi_);
  r_.drawPanel(TFT_RED, "CRASHED", reason_, l2, l3);
  promptOn_ = true;
  promptAt_ = millis();
  r_.drawPrompt("TAP TO CONTINUE", 80 + 150 - 26, true);
}

void Game::updatePanel(uint32_t now) {
  if (now - promptAt_ > 500) {
    promptAt_ = now;
    promptOn_ = !promptOn_;
    if (state_ == State::Landed) {
      char p[20];
      snprintf(p, sizeof(p), "TAP: LEVEL %d", level_ + 1);
      r_.drawPrompt(p, 80 + 150 - 26, promptOn_);
    } else {
      r_.drawPrompt("TAP TO CONTINUE", 80 + 150 - 26, promptOn_);
    }
  }
  if (!tapped(now)) return;
  if (state_ == State::Landed) {
    // Next level: carry leftover fuel plus a refill, capped.
    ++level_;
    lander_.fuel = min(cfg::kFuelMax, lander_.fuel + cfg::kFuelRefill);
    startLevel();
  } else {
    enterTitle();
  }
}
