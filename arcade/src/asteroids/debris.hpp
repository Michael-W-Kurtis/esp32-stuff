// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: namespace ast only.
#pragma once
#include <Arduino.h>
#include "gameobject.hpp"

namespace ast {

class Debris : public GameObject
{
    public:
        explicit Debris(GameObject *starter);
        void Move(float d) override ;

    private:
        float _lifespan = 2.0;
};

}  // namespace ast
