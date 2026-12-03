// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: draws into the shared TFT_eSprite instead of straight to the TFT. The
// original erase-old/draw-new bookkeeping (OldPosition, RemoveFromScreen) is
// gone: the game clears the field every frame and every object redraws itself,
// and each object records its on-screen bounds so only changed rectangles are
// pushed. Bounds checks take the play-field size. Destructor is virtual.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "../display.h"
#include "vector2DF.hpp"
#include "ast_config.h"

namespace ast {

class GameObject
{
    public:

        Vector2DF Position;

        Vector2DF Velocity;
        Vector2DF Acceleration;

        Vector2DF Size;
        float Radius = 0;
        float vR = 0;

        int PolygonPoints = 0;

        int16_t OutOfBoundsMethod = 0;
        int16_t ObjectType = 0;

        uint32_t Color = kFg;

        bool Visible = true;
        bool Gravity = true;
        bool Delete = false;

        Rect Bounds;   // PORT: screen-space bounds of the last Render()

        void Setup(int16_t numpoints, Vector2DF *points, float scale = 1.0f);
        virtual void Move(float d);

        void SetOrientation(float d);
        float GetOrientation();

        virtual void Render(TFT_eSprite* spr);
        bool OutOfBoundsCheck(int w, int h);
        bool CollidesWith(GameObject * go2);
        bool PointInPolygon(Vector2DF point);

        virtual ~GameObject();

    private:
        Vector2DF *_points = NULL;
        Vector2DF *_rotatedpoints = NULL;
        float _orientation = 0;
        void RenderLines(TFT_eSprite* spr, uint16_t color, Vector2DF position, Vector2DF *points);
};

}  // namespace ast
