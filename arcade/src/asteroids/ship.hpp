// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: the RotaryEncoder is replaced by ShipInput (touch zones from the
// control strip); rotation is continuous (deg/s) rather than per encoder click.
#pragma once
#include <Arduino.h>
#include "gameobject.hpp"

namespace ast {

struct ShipInput {
    bool left = false, right = false, thrust = false, fire = false;
};

class Ship : public GameObject
{
    public:
        Ship();
        // Applies rotation + thrust for dt seconds; returns true if a shot is wanted.
        bool Control(const ShipInput& in, float dt);
        void Move(float d) override;   // PORT: adds a speed cap

    private:
        float _acceleration = kShipAccel;
};

}  // namespace ast
