// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

// PORT: no TFT_eSPI*; takes the field size and the shared sprite. Gravity/drag
// hooks kept (unused by Asteroids). RemoveFromScreen is gone (field is redrawn
// every frame). Gains CollectBounds() for dirty-rectangle pushes.
#pragma once
#include <Arduino.h>
#include <list>
#include <TFT_eSPI.h>
#include "gameobject.hpp"

namespace ast {

// PORT: collects the on-screen bounds of everything drawn in a frame.
class DirtySet
{
    public:
        static constexpr int kMax = 100;
        Rect r[kMax];
        int n = 0;
        void clear() { n = 0; }
        void add(const Rect& b)
        {
            if(b.empty()) return;
            if(n < kMax) r[n++] = b;
            else r[kMax - 1].add(b);   // overflow: grow the last rect
        }
};

class GameWorld
{
    public:

        GameWorld(TFT_eSprite* spr, int w, int h);
        ~GameWorld();

        bool AddObject(GameObject *obj);
        bool RemoveObject(GameObject *obj);

        void Loop(float elapsed);
        void MoveObjects(float elapsed);
        void RenderObjects();
        void Clear();
        void Cleanup();
        int CountObjects(int type);
        std::list<GameObject *>* GetObjects();

        GameObject* CollisionCheck(GameObject *go, int objecttype);
        void Explode(GameObject *go);

        int Width = 0;
        int Height = 0;

        bool _gravityenabled = false;
        void SetGravity(Vector2DF grav);

        bool _dragenabled = false;
        void SetDrag(float drag);
        void SetDirtySink(DirtySet* d) { _sink = d; }   // PORT
    private:
        DirtySet* _sink = NULL;
        std::list<GameObject *>* _objects;
        TFT_eSprite* _spr;
        Vector2DF _gravity = Vector2DF(0,0);
        float _drag = 1;
        unsigned long _lastCleanup;
};

}  // namespace ast
