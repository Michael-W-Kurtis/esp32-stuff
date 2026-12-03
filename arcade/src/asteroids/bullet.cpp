// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: namespace; bullet starts at the ship's (scaled) nose.
#include "bullet.hpp"

namespace ast {

Bullet::Bullet(GameObject *starter)
{
        ObjectType = 3;
        OutOfBoundsMethod = 2;
        Size = Vector2DF(1,1);
        Radius = 1;
        Color = TFT_YELLOW;

        float r = degreesToRadians(starter->GetOrientation() + 90.0f);

        Position.X = starter->Position.X + cos(r) * 4.0f * kShipScale * kGfxScale;
        Position.Y = starter->Position.Y + sin(r) * 4.0f * kShipScale * kGfxScale;

        Velocity.X = starter->Velocity.X + cos(r) * _speed;
        Velocity.Y = starter->Velocity.Y + sin(r) * _speed;
}

}  // namespace ast
