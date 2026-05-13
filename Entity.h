#pragma once
#include <SFML/Graphics.hpp>

// -------------------------------------------------------
// Abstract base class for all game entities (enemies & towers).
// -------------------------------------------------------
class Entity
{
public:
    Entity() : mX(0.f), mY(0.f), mAlive(true) {}
    virtual ~Entity() {}

    // Pure virtual interface
    virtual void update(float dt) = 0;
    virtual void render(sf::RenderWindow& window) = 0;

    float getX() const { return mX; }
    float getY() const { return mY; }

    bool isAlive() const { return mAlive; }
    void setAlive(bool v) { mAlive = v; }

    // Operator overload: compare entities by distance to a reference point
    bool operator<(const Entity& other) const
    {
        return (mX * mX + mY * mY) < (other.mX * other.mX + other.mY * other.mY);
    }

protected:
    float mX, mY;
    bool  mAlive;
};
