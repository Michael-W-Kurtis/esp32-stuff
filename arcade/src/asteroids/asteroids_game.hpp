// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.
// PORT: AsteroidsGame from MultiArcade, restructured as an App for the arcade
// firmware: touch strip input instead of the rotary encoder, no buzzer, draws
// into the shared sprite with dirty-rectangle pushes, tap-to-start / tap after
// game over, high score in NVS, MENU button to leave. Game rules are the original's.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "../app.h"
#include "../display.h"
#include "../input.h"
#include "GameWorld.hpp"
#include "ship.hpp"
#include "bullet.hpp"
#include "asteroid.hpp"
#include "ast_config.h"

namespace ast {

class AsteroidsGame : public App
{
    public:
        AsteroidsGame(Display& display, Input& input);
        ~AsteroidsGame() override;   // frees the world, the ship and closes NVS
        void tick(float dt) override;
        bool wantsExit() const override { return _exit; }

    private:
        Display& _disp;
        Input& _in;
        TFT_eSprite& _spr;
        bool _exit = false;

        Ship *_ship = nullptr;
        float _reloadtime = kReload;
        float _lastshot = 0;

        GameWorld* _world = nullptr;

        int lives = kStartLives;
        int score = 0;
        int level = 0;
        int hiscore = 0;
        bool newHigh = false;

        float stagetimer = 0;
        int16_t GameStage = 0;   // 0 title, 1 playing, 2 game over, 3 ship destroyed (waiting)
        uint32_t stageSince = 0;

        // drawing state
        DirtySet _cur, _prev;
        Rect _work[2 * DirtySet::kMax];
        bool _fullPush = false;   // push the whole screen at the end of this frame
        bool _fullNext = false;   // ...or at the end of the next one (after a clean redraw)
        bool _hudValid = false;
        int _hudScore = -1, _hudLevel = -1, _hudLives = -1;
        bool _stripValid = false;
        ShipInput _stripShown;
        bool _promptOn = true;
        uint32_t _promptAt = 0;
        Preferences _prefs;

        void StartLevel(int l);
        void SpawnBackdrop();
        void ProcessShip(float elapsed, const ShipInput& in);
        void ProcessObjects(float elapsed);
        void SetStage(int s);
        bool Tapped(uint32_t now) const;
        ShipInput ReadZones() const;

        void BeginField();
        void EndField();
        void DrawText(const char* s, int y, uint16_t color, int size);
        void DrawHud(bool force);
        void DrawStrip(const ShipInput& in);
        void BlinkPrompt(uint32_t now, const char* text, int y);
};

}  // namespace ast
