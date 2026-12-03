// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.
// PORT: see asteroids_game.hpp. The structure of StartLevel / ProcessShip /
// ProcessObjects / the stage machine follows the original AsteroidsGame::Loop.
#include "asteroids_game.hpp"

namespace ast {

AsteroidsGame::AsteroidsGame(Display& display, Input& input)
    : _disp(display), _in(input), _spr(display.spr)
{
    _spr.resetViewport();
    _spr.fillSprite(kBg);
    _prefs.begin("asteroids", false);
    hiscore = (int)_prefs.getUInt("hi", 0);

    _world = new GameWorld(&_spr, kFieldW, kFieldH);
    _world->SetDirtySink(&_cur);
    _ship = new Ship();
    SetStage(0);
    SpawnBackdrop();
    _fullPush = true;   // first frame: show everything
    Serial.println("Asteroids (MultiArcade port) started");
}

AsteroidsGame::~AsteroidsGame()
{
    delete _world;   // deletes every asteroid, bullet and debris piece
    delete _ship;
    _prefs.end();
}

void AsteroidsGame::SetStage(int s)
{
    GameStage = s;
    stageSince = millis();
    _promptOn = true;
    _promptAt = millis();
    _fullNext = true;   // the frame that changes stage may still hold the old screen's text
}

// PORT: slow drifting rocks behind the title screen.
void AsteroidsGame::SpawnBackdrop()
{
    _world->Clear();
    for(int i = 0; i < 5; i++)
    {
        Asteroid *ast = new Asteroid(3, kFieldW, kFieldH);
        _world->AddObject(ast);
    }
}

void AsteroidsGame::StartLevel(int l)
{
    level = l;

    _ship->Position = Vector2DF(kFieldW/2, kFieldH/2);
    _ship->Velocity = Vector2DF(0,0);
    _ship->Acceleration = Vector2DF(0,0);
    _ship->SetOrientation(180);

    _world->Clear();

    int numa = 3 + l;
    for(int i = 0; i < numa; i++)
    {
        int sc = 3; // We want Size 3 asteroids

        if(random(50) < (l*3))
            sc = 4;         // but sometimes size 4 ones. the higher the level, the more size 4 asteroids are coming

        Asteroid *ast = new Asteroid(sc, kFieldW, kFieldH);
        _world->AddObject(ast);
    }
    _fullNext = true;
}

void AsteroidsGame::ProcessShip(float elapsed, const ShipInput& in)
{
    bool fire = _ship->Control(in, elapsed);
    _ship->Move(elapsed);
    _ship->OutOfBoundsCheck(kFieldW, kFieldH);
    _ship->Render(&_spr);
    _cur.add(_ship->Bounds);

    GameObject *shipcoll = _world->CollisionCheck(_ship, 2);
    if(shipcoll != NULL)
    {

        _world->Explode(shipcoll);
        _world->Explode(_ship);
        // (original: _buzz->PlayNoise(350); no sound hardware here)

        shipcoll->Delete = true;

        lives--;
        if(lives == 0)
        {
            if(score > hiscore)
            {
                hiscore = score;
                newHigh = true;
                _prefs.putUInt("hi", (uint32_t)hiscore);
            }
            SetStage(2);
            return;
        }
        else
        {
            stagetimer = kRespawnDelay;
            SetStage(3);
            return;
        }
    }

    if(fire && _lastshot >= _reloadtime)
    {
        Bullet *bullet = new Bullet(_ship);
        _world->AddObject(bullet);
        _lastshot = 0;
        // (original: _buzz->PlayTone(100, 50);)
    }
}

void AsteroidsGame::ProcessObjects(float elapsed)
{
    (void)elapsed;
    std::list<GameObject *>* _objects = _world->GetObjects();
    for (GameObject *obj : *_objects)
    {
        if(obj->ObjectType == 3 && !obj->Delete)
        {
            GameObject *coll = _world->CollisionCheck(obj, 2);
            if(coll != NULL)
            {
                obj->Delete = true;
                coll->Delete = true;

                Asteroid *ast = static_cast<Asteroid *>(coll);
                int s = ast->Sizeclass;
                score+=ast->Sizeclass * 5;
                if(s > 2)
                {
                    for(int i = 0; i < s; i++)
                    {
                        Asteroid *asn = new Asteroid(s-1, kFieldW, kFieldH);
                        asn->Position = ast->Position;
                        asn->Velocity = asn->Velocity * (double)1.5;
                        _world->AddObject(asn);
                    }
                }
                else
                {
                    _world->Explode(coll);
                }
            }
        }
    }
}

bool AsteroidsGame::Tapped(uint32_t now) const
{
    return _in.pressEdge && (now - stageSince) > board::kTapLockoutMs;
}

// Strip zones: [ < ][ > ][THRUST][FIRE], 60 px each.
ShipInput AsteroidsGame::ReadZones() const
{
    ShipInput s;
    if(_in.touching && _in.y >= (kStripTop - kStripHitSlop))
    {
        int z = _in.x / (board::kW / 4);
        s.left = (z == 0);
        s.right = (z == 1);
        s.thrust = (z == 2);
        s.fire = (z >= 3);
    }
    return s;
}

void AsteroidsGame::tick(float dt)
{
    if(dt > kMaxDt) dt = kMaxDt;
    const uint32_t now = millis();

    // MENU button (top-right corner) works on every screen.
    if(_in.menuPressed())
    {
        _exit = true;
        return;
    }

    const ShipInput zones = ReadZones();
    _lastshot += dt;

    BeginField();

    // Move + draw all the objects (original: _world->Loop(elapsed))
    _world->Loop(dt);

    if(GameStage == 0)
    {
        DrawText("ASTEROIDS", 60, TFT_WHITE, 2);
        char buf[28];
        snprintf(buf, sizeof(buf), "HIGH SCORE %d", hiscore);
        DrawText(buf, 104, TFT_YELLOW, 1);
        BlinkPrompt(now, "TAP TO START", 140);
        DrawText("Bottom strip: < > rotate (auto-fires),", 182, TFT_LIGHTGREY, 0);
        DrawText("THRUST, FIRE.  MENU = top right.", 194, TFT_LIGHTGREY, 0);
        if(Tapped(now))
        {
            score = 0;
            lives = kStartLives;
            newHigh = false;
            SetStage(1);
            StartLevel(1);
        }
    } else if(GameStage == 1)
    {
        ProcessShip(dt, zones);
        ProcessObjects(dt);

        int asteroidsleft = _world->CountObjects(2);

        if(GameStage == 1 && asteroidsleft == 0)
        {
            score += level * 5;
            StartLevel(level + 1);
        }
    } else if(GameStage == 3)
    {
        ProcessObjects(dt);
        stagetimer -= dt;
        if(stagetimer <= 0)
        {
            StartLevel(level);
            SetStage(1);
        }
    } else if(GameStage == 2)
    {
        ProcessObjects(dt);
        DrawText("GAME OVER", 70, TFT_RED, 2);
        char buf[28];
        snprintf(buf, sizeof(buf), "SCORE %d", score);
        DrawText(buf, 108, TFT_WHITE, 1);
        if(newHigh) DrawText("NEW HIGH SCORE!", 128, TFT_YELLOW, 1);
        else { snprintf(buf, sizeof(buf), "HIGH %d", hiscore); DrawText(buf, 128, TFT_YELLOW, 1); }
        BlinkPrompt(now, "TAP TO CONTINUE", 152);
        DrawText("MENU = top right", 184, TFT_LIGHTGREY, 0);
        if(Tapped(now))
        {
            SetStage(0);
            SpawnBackdrop();
        }
    }

    EndField();
    DrawHud(false);
    if(!_stripValid || zones.left != _stripShown.left || zones.right != _stripShown.right ||
       zones.thrust != _stripShown.thrust || zones.fire != _stripShown.fire)
        DrawStrip(zones);
}

// ------------------------------------------------------------------ drawing

void AsteroidsGame::BeginField()
{
    _cur.clear();
    _spr.resetViewport();
    _spr.setViewport(0, kFieldTop, kFieldW, kFieldH, false);   // clip to the play field
    _spr.fillRect(0, kFieldTop, kFieldW, kFieldH, kBg);
}

// Pushes only what changed: union of this frame's and last frame's object bounds,
// overlapping rectangles merged.
void AsteroidsGame::EndField()
{
    _spr.resetViewport();

    const bool doFull = _fullPush;
    _fullPush = _fullNext;
    _fullNext = false;
    if(doFull)
    {
        _disp.pushAll();
        _hudValid = false;
        _stripValid = false;
        _prev = _cur;
        return;
    }

    int n = 0;
    auto push = [&](const Rect& b)
    {
        if(b.empty()) return;
        Rect r;
        r.x0 = max(0, (int)b.x0 - 2);
        r.x1 = min(kFieldW - 1, (int)b.x1 + 2);
        r.y0 = max(kFieldTop, (int)b.y0 - 2);
        r.y1 = min(kFieldTop + kFieldH - 1, (int)b.y1 + 2);
        if(r.empty()) return;
        _work[n++] = r;
    };
    for(int i = 0; i < _prev.n; i++) push(_prev.r[i]);
    for(int i = 0; i < _cur.n; i++) push(_cur.r[i]);

    bool merged;
    do
    {
        merged = false;
        for(int i = 0; i < n; i++)
            for(int j = i + 1; j < n; j++)
                if(_work[i].touches(_work[j], 1))
                {
                    _work[i].add(_work[j]);
                    _work[j] = _work[--n];
                    merged = true;
                    j--;
                }
    } while(merged);

    for(int i = 0; i < n; i++)
        _disp.pushRect(_work[i]);

    _prev = _cur;
}

// size 0 = font 1 (6x8), 1 = font 2, 2 = font 2 doubled. Centered at x=120.
void AsteroidsGame::DrawText(const char* s, int y, uint16_t color, int size)
{
    _spr.setTextDatum(TC_DATUM);
    _spr.setTextColor(color);
    if(size == 0) { _spr.setTextFont(1); _spr.setTextSize(1); }
    else { _spr.setTextFont(2); _spr.setTextSize(size); }
    _spr.drawString(s, kFieldW / 2, kFieldTop + y);
}

void AsteroidsGame::BlinkPrompt(uint32_t now, const char* text, int y)
{
    if(now - _promptAt > 500)
    {
        _promptAt = now;
        _promptOn = !_promptOn;
        Rect r;
        r.add(20, kFieldTop + y);
        r.add(kFieldW - 20, kFieldTop + y + 18);
        _cur.add(r);   // make sure the toggle gets pushed
    }
    if(_promptOn) DrawText(text, y, TFT_YELLOW, 1);
}

void AsteroidsGame::DrawHud(bool force)
{
    if(!force && _hudValid && _hudScore == score && _hudLevel == level && _hudLives == lives)
        return;
    _hudScore = score; _hudLevel = level; _hudLives = lives; _hudValid = true;

    _spr.resetViewport();
    _spr.fillRect(0, 0, kFieldW, kHudH, kBg);
    _spr.drawFastHLine(0, kHudH - 1, kFieldW, TFT_DARKGREY);
    _spr.setTextFont(2);
    _spr.setTextSize(1);
    _spr.setTextDatum(TL_DATUM);
    _spr.setTextColor(TFT_WHITE);
    char buf[40];
    snprintf(buf, sizeof(buf), "SC %d  LV %d  SHIPS %d", score, level, lives);
    _spr.drawString(buf, 4, 3);
    drawMenuButton(_spr);
    _disp.pushRect(0, 0, kFieldW, kHudH);
}

void AsteroidsGame::DrawStrip(const ShipInput& in)
{
    _stripShown = in;
    _stripValid = true;
    _spr.resetViewport();
    _spr.fillRect(0, kStripTop, kFieldW, kStripH, kBg);
    _spr.drawFastHLine(0, kStripTop, kFieldW, TFT_DARKGREY);

    const int zw = board::kW / 4;       // 60
    const int by = kStripTop + 4, bh = kStripH - 8;
    const int cy = by + bh / 2;
    auto box = [&](int z, uint16_t c, bool on)
    {
        int x = z * zw + 3, w = zw - 6;
        if(on) _spr.fillRoundRect(x, by, w, bh, 6, c);
        else _spr.drawRoundRect(x, by, w, bh, 6, c);
    };
    box(0, TFT_CYAN, in.left);
    box(1, TFT_CYAN, in.right);
    box(2, TFT_ORANGE, in.thrust);
    box(3, TFT_RED, in.fire);

    int cx0 = zw / 2, cx1 = zw + zw / 2;
    uint16_t a0 = in.left ? TFT_BLACK : TFT_CYAN, a1 = in.right ? TFT_BLACK : TFT_CYAN;
    _spr.fillTriangle(cx0 - 10, cy, cx0 + 8, cy - 11, cx0 + 8, cy + 11, a0);
    _spr.fillTriangle(cx1 + 10, cy, cx1 - 8, cy - 11, cx1 - 8, cy + 11, a1);

    _spr.setTextDatum(MC_DATUM);
    _spr.setTextFont(2);
    _spr.setTextSize(1);
    _spr.setTextColor(in.thrust ? TFT_BLACK : TFT_ORANGE);
    _spr.drawString("THRUST", 2 * zw + zw / 2, cy);
    _spr.setTextColor(in.fire ? TFT_BLACK : TFT_RED);
    _spr.drawString("FIRE", 3 * zw + zw / 2, cy);

    _disp.pushRect(0, kStripTop, kFieldW, kStripH);
}

}  // namespace ast
