// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: namespace; debris uses the shared outline scale; fades to the
// background colour as before (black on the cleared field = invisible).
#include "debris.hpp"

namespace ast {

Debris::Debris(GameObject *starter)
{
    ObjectType = 4;
    Position = starter->Position;
    Velocity =starter->Velocity * 0.5 + Vector2DF(random(20) - 10, random(20)- 10);

    Vector2DF *p = new Vector2DF[3];
    p[0] = Vector2DF(random(5) - 2.5, random(5) - 2.5);
    p[1] = Vector2DF(random(5) - 2.5, random(5) - 2.5);
    p[2] = Vector2DF(random(5) - 2.5, random(5) - 2.5);

    GameObject::Setup(3, p, kGfxScale);
    SetOrientation(random(360));
    vR = random(50) - 25;
}

void Debris::Move(float d)
{
    _lifespan -= d;

    if(_lifespan <= 0)
        Delete = true;

    if(_lifespan > 2)
        Color = TFT_LIGHTGREY;
    else if(_lifespan > 1)
        Color = TFT_DARKGREY;
    else
        Color = TFT_BLACK;

    GameObject::Move(d);
}

}  // namespace ast
