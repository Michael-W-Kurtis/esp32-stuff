// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: namespace ast only.
#pragma once
#include <Arduino.h>
#include "gameobject.hpp"

namespace ast {

class Bullet: public GameObject
{
    public:
        explicit Bullet(GameObject *start);

    private:
        float _speed = 120;
};

}  // namespace ast
