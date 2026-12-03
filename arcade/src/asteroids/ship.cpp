// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

#include <math.h>
#include "ship.hpp"

namespace ast {

Ship::Ship()
{
    OutOfBoundsMethod = 1;
    ObjectType = 1;
    double scale = 1.5;
    // Original outline; PORT: extra kShipScale/kGfxScale because the screen is bigger.
    GameObject::Setup(4, new Vector2DF[4] {Vector2DF(0.0f,4.0f) * scale, Vector2DF(2.0f,-2.0f)* scale, Vector2DF(0.0f,0.0f)* scale, Vector2DF(-2.0f,-2.0f)* scale},
                      kShipScale * kGfxScale);
    SetOrientation(180);   // PORT: nose up on a portrait screen (original pointed down at start)
}

bool Ship::Control(const ShipInput& in, float dt)
{
    float dir = 0.0f;
    if(in.right) dir += 1.0f;
    if(in.left)  dir -= 1.0f;

    if(dir != 0.0f)
    {
        float nr = this->GetOrientation() + dir * kShipRotateRate * dt;
        while(nr >= 360.0f)
            nr -= 360.0f;

        while(nr < 0.0f)
            nr += 360.0f;

        SetOrientation(nr);
    }

    if(in.thrust)  // Accelerate
    {
        float r = degreesToRadians(this->GetOrientation() + 90.0f);
        Acceleration = Vector2DF(cos(r), sin(r)) * _acceleration;
    }
    else
    {
        Acceleration = Vector2DF(0,0);
    }

    // Fire: the FIRE button, or (single-touch panel) while a rotate button is held.
    return in.fire || (kAutoFireWhileRotating && dir != 0.0f);
}

void Ship::Move(float d)
{
    GameObject::Move(d);
    float sp = Velocity.Length();
    if(sp > kShipMaxSpeed)
        Velocity = Velocity * (double)(kShipMaxSpeed / sp);
}

}  // namespace ast
