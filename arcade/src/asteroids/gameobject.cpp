// Asteroids for the arcade firmware: a port of the Asteroids game from MultiArcade
// (https://github.com/mortara/MultiArcade, commit 92f2b93), Copyright (c) 2023
// Patrick Mortara, MIT License (see LICENSE-MultiArcade in this folder).
// Modified for this project: see the "PORT:" comments and README.md.

#include "gameobject.hpp"

namespace ast {

static double determinant(Vector2DF vec1, Vector2DF vec2){
     return vec1.X * vec2.Y - vec1.Y * vec2.X;
 }

 //one edge is a-b, the other is c-d
static bool edgeIntersection(Vector2DF a, Vector2DF b, Vector2DF c, Vector2DF d){
     double det = determinant(b - a, c - d);
     double t   = determinant(c - a, c - d) / det;
     double u   = determinant(b - a, c - a) / det;
     if ((t < 0) || (u < 0) || (t > 1) || (u > 1)) {
        return false;
     } else {
        return true;
     }
 }

// PORT: optional uniform scale applied to the outline (screen is larger than the original's).
void GameObject::Setup(int16_t num, Vector2DF *points, float scale)
{
    PolygonPoints = num;
    _points = points;
    _rotatedpoints = new Vector2DF[PolygonPoints] {};
    for(int i = 0; i < PolygonPoints; i++)
    {
       _points[i].X *= scale;
       _points[i].Y *= scale;
       if(_points[i].Length() > Radius)
            Radius = _points[i].Length();

       _rotatedpoints[i] = _points[i];
    }
    SetOrientation(0);
}

GameObject::~GameObject()
{
    if(_points != NULL)
        delete[] _points;

    if(_rotatedpoints != NULL)
        delete[] _rotatedpoints;
}

void GameObject::SetOrientation(float d)
{

    if(PolygonPoints == 0 || (int)d == (int)_orientation)
    {
        _orientation = d;
        return;
    }

    _orientation = d;
    float r = degreesToRadians(d);

    for(int i = 0; i < PolygonPoints; i++)
    {
        _rotatedpoints[i] = _points[i].GetRotated(r);
    }
}

float GameObject::GetOrientation()
{
    return _orientation;
}

void GameObject::Move(float d)
{
    Velocity = Velocity + Acceleration * d;
    Position = Position + Velocity * d;
    SetOrientation(_orientation + vR * d);
}

// PORT: always draws (the field is cleared every frame) and records Bounds.
void GameObject::Render(TFT_eSprite* spr)
{
    Bounds = Rect();
    if(!Visible)
        return;

    if(PolygonPoints == 0)
    {
        int x = (int)Position.X, y = (int)Position.Y + kFieldTop;
        spr->fillRect(x, y, 2, 2, Color);   // PORT: 2x2 so bullets are visible
        Bounds.add(x, y);
        Bounds.add(x + 1, y + 1);
    }
    else
    {
        RenderLines(spr, Color, Position, _rotatedpoints);
    }
}

void GameObject::RenderLines(TFT_eSprite* spr, uint16_t color, Vector2DF position, Vector2DF *points)
{
    Vector2DF drawcurrent = points[0];
    for(int i = 1; i < PolygonPoints; i++)
    {
        int x0 = position.X + drawcurrent.X, y0 = position.Y + drawcurrent.Y + kFieldTop;
        int x1 = position.X + points[i].X,   y1 = position.Y + points[i].Y + kFieldTop;
        spr->drawLine(x0, y0, x1, y1, color);
        Bounds.add(x0, y0);
        Bounds.add(x1, y1);
        drawcurrent = points[i];
    }

    int x0 = position.X + drawcurrent.X, y0 = position.Y + drawcurrent.Y + kFieldTop;
    int x1 = position.X + points[0].X,   y1 = position.Y + points[0].Y + kFieldTop;
    spr->drawLine(x0, y0, x1, y1, color);
    Bounds.add(x0, y0);
    Bounds.add(x1, y1);
}

// PORT: takes the play-field size instead of a TFT_eSPI*.
bool GameObject::OutOfBoundsCheck(int w, int h)
{
    // Nothing happens when object leaves the screen
    if(OutOfBoundsMethod == 0)
        return false;

    // When leaving the screen on one side, the object will return to screen on the other
    if(OutOfBoundsMethod == 1)
    {
        int16_t margin = 8;

        if((Position.X - Radius - margin) >  w && Velocity.X >= 0)
            Position.X = 0 - margin;

        if((Position.Y - Radius - margin) >  h && Velocity.Y >= 0)
            Position.Y = 0 - margin;

        if((Position.X + Radius + margin) < 0 && Velocity.X <= 0)
            Position.X =  w + margin;

        if((Position.Y + Radius + margin) < 0 && Velocity.Y <= 0)
            Position.Y = h + margin;

        return false;
    }

    // When leaving the screen, object will be deleted
    if(OutOfBoundsMethod == 2)
    {
        int16_t margin = 16;

        if((Position.X - Radius - margin) > w || (Position.Y - Radius - margin) > h || (Position.X + Radius + margin) < 0 || (Position.Y + Radius + margin) < 0)
        {
            return true;
        }

    }

    if(OutOfBoundsMethod == 3)
    {
        if(Position.X < 0)
        {
            Position.X = 0;
            Velocity.X = 0;
            Acceleration.X = 0;
        } else if(Position.X + Size.X > w)
        {
            Position.X = w - Size.X;
            Velocity.X = 0;
            Acceleration.X = 0;
        }

        if(Position.Y < 0)
        {
            Position.Y = 0;
            Velocity.Y = 0;
            Acceleration.Y = 0;
        } else if(Position.Y + Size.Y > h)
        {
            Position.Y = h - Size.Y;
            Velocity.Y = 0;
            Acceleration.Y = 0;
        }
    }

    return false;
}

bool GameObject::CollidesWith(GameObject * go2)
{
    if(go2->PolygonPoints > 0 && PolygonPoints > 0)
    {
        float dist = Position.DistanceSquared(go2->Position);
        if(dist > (Radius + go2->Radius) * (Radius + go2->Radius))
            return false;

        for(int p1 = 0; p1 < PolygonPoints; p1++)
        {
            Vector2DF v1s = Position + _rotatedpoints[p1];

            int next = p1+1;
            if(next == PolygonPoints)
                next = 0;

            Vector2DF v1e = Position + _rotatedpoints[next];

            for(int p2 = 0; p2 < go2->PolygonPoints; p2++)
            {
                Vector2DF v2s = go2->Position + go2->_rotatedpoints[p2];

                next = p2+1;
                if(next == go2->PolygonPoints)
                    next = 0;

                Vector2DF v2e = go2->Position + go2->_rotatedpoints[next];
                if(edgeIntersection(v1s, v1e, v2s, v2e))
                    return true;
            }
        }
        return false;
    } else if(go2->PolygonPoints > 0)
    {
        return go2->PointInPolygon(Position);
    } else if(PolygonPoints > 0)
    {
        return PointInPolygon(go2->Position);
    }
    else if(!( (go2->Position.X) > (Position.X+Size.X) || (go2->Position.X+go2->Size.X) < Position.X || (go2->Position.Y) > (Position.Y + Size.Y) || (go2->Position.Y+go2->Size.Y) < Position.Y))
        return true;

    return false;
}

bool GameObject::PointInPolygon(Vector2DF test) {
    test = test - Position;
    int i, j, nvert = PolygonPoints;
    bool c = false;
    for (i = 0, j = nvert-1; i < nvert; j = i++) {
        if ( ((_rotatedpoints[i].Y>test.Y) != (_rotatedpoints[j].Y>test.Y)) &&
        (test.X < (_rotatedpoints[j].X-_rotatedpoints[i].X) * (test.Y-_rotatedpoints[i].Y) / (_rotatedpoints[j].Y-_rotatedpoints[i].Y) + _rotatedpoints[i].X) )
        c = !c;
    }
    return c;

}

}  // namespace ast
