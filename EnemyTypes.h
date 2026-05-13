#pragma once
#include "Enemy.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// -------------------------------------------------------
// BasicEnemy  — brown square fallback / sprite
// -------------------------------------------------------
class BasicEnemy : public Enemy
{
public:
    BasicEnemy(int pathColsArr[], int pathRowsArr[], int pathCount,
               sf::Texture* tex = nullptr)
        : Enemy(80.f, 100.f, GOLD_BASIC, pathColsArr, pathRowsArr, pathCount,
                tex, 18.f)
    {}

    void render(sf::RenderWindow& window) override
    {
        if (!drawSprite(window))
        {
            float size = mSpriteHalfSize;
            sf::RectangleShape shape(sf::Vector2f(size * 2.f, size * 2.f));
            shape.setOrigin(size, size);
            shape.setPosition(mX, mY);
            shape.setFillColor(sf::Color(160, 82, 45));
            shape.setOutlineColor(sf::Color::Black);
            shape.setOutlineThickness(1.f);
            window.draw(shape);
        }
        drawHpBar(window, mX, mY, mSpriteHalfSize, 4.f);
    }
};

// -------------------------------------------------------
// FastEnemy  — yellow diamond fallback / sprite
// -------------------------------------------------------
class FastEnemy : public Enemy
{
public:
    FastEnemy(int pathColsArr[], int pathRowsArr[], int pathCount,
              sf::Texture* tex = nullptr)
        : Enemy(160.f, 40.f, GOLD_FAST, pathColsArr, pathRowsArr, pathCount,
                tex, 12.f)
    {}

    void render(sf::RenderWindow& window) override
    {
        if (!drawSprite(window))
        {
            float r = mSpriteHalfSize;
            sf::CircleShape shape(r, 4);
            shape.setOrigin(r, r);
            shape.setRotation(45.f);
            shape.setPosition(mX, mY);
            shape.setFillColor(sf::Color(255, 215, 0));
            shape.setOutlineColor(sf::Color::Black);
            shape.setOutlineThickness(1.f);
            window.draw(shape);
        }
        drawHpBar(window, mX, mY, mSpriteHalfSize, 4.f);
    }
};

// -------------------------------------------------------
// TankEnemy  — dark-grey large square fallback / sprite
// -------------------------------------------------------
class TankEnemy : public Enemy
{
public:
    TankEnemy(int pathColsArr[], int pathRowsArr[], int pathCount,
              sf::Texture* tex = nullptr)
        : Enemy(40.f, 500.f, GOLD_TANK, pathColsArr, pathRowsArr, pathCount,
                tex, 22.f)
    {}

    void render(sf::RenderWindow& window) override
    {
        if (!drawSprite(window))
        {
            float size = mSpriteHalfSize;
            sf::RectangleShape shape(sf::Vector2f(size * 2.f, size * 2.f));
            shape.setOrigin(size, size);
            shape.setPosition(mX, mY);
            shape.setFillColor(sf::Color(60, 60, 60));
            shape.setOutlineColor(sf::Color(200, 200, 200));
            shape.setOutlineThickness(2.f);
            window.draw(shape);
        }
        drawHpBar(window, mX, mY, mSpriteHalfSize, 5.f);
    }
};

// -------------------------------------------------------
// FlyingEnemy  — flies straight entry->exit, triangle fallback / sprite
// -------------------------------------------------------
class FlyingEnemy : public Enemy
{
public:
    FlyingEnemy(int pathColsArr[], int pathRowsArr[], int pathCount,
                sf::Texture* tex = nullptr)
        : Enemy(110.f, 70.f, GOLD_FLYING, pathColsArr, pathRowsArr, pathCount,
                tex, 14.f)
        , mExitX(0.f), mExitY(0.f), mDirX(1.f), mDirY(0.f)
    {
        sf::Vector2f entry = cellCenter(pathColsArr[0], pathRowsArr[0]);
        mX = entry.x;
        mY = entry.y;

        sf::Vector2f exitPt = cellCenter(pathColsArr[pathCount - 1], pathRowsArr[pathCount - 1]);
        mExitX = exitPt.x;
        mExitY = exitPt.y;

        float dx  = mExitX - mX;
        float dy  = mExitY - mY;
        float len = std::sqrt(dx * dx + dy * dy);
        mDirX = (len > 0.f) ? dx / len : 1.f;
        mDirY = (len > 0.f) ? dy / len : 0.f;

        mFacingAngle = std::atan2(mDirY, mDirX) * 180.f / 3.14159f;
    }

    void move(float dt) override
    {
        if (mReachedExit || !mAlive) return;

        float effectiveSpeed = mSpeed * mSlowFactor;
        mX += mDirX * effectiveSpeed * dt;
        mY += mDirY * effectiveSpeed * dt;

        float dx = mExitX - mX;
        float dy = mExitY - mY;
        if (std::sqrt(dx * dx + dy * dy) < 5.f)
        {
            mReachedExit = true;
            mAlive = false;
        }
    }

    float getProgress() const
    {
        sf::Vector2f startPt = cellCenter(mPathCols[0], mPathRows[0]);
        float totalDx = mExitX - startPt.x;
        float totalDy = mExitY - startPt.y;
        float total   = std::sqrt(totalDx * totalDx + totalDy * totalDy);
        if (total < 1.f) return 1.f;
        float dx   = mX - startPt.x;
        float dy   = mY - startPt.y;
        float done = std::sqrt(dx * dx + dy * dy);
        return done / total;
    }

    void render(sf::RenderWindow& window) override
    {
        if (!drawSprite(window))
        {
            float r = mSpriteHalfSize;
            sf::CircleShape shape(r, 3);
            shape.setOrigin(r, r);
            shape.setPosition(mX, mY);
            shape.setFillColor(sf::Color(135, 206, 235));
            shape.setOutlineColor(sf::Color::Black);
            shape.setOutlineThickness(1.f);
            window.draw(shape);
        }
        drawHpBar(window, mX, mY, mSpriteHalfSize, 4.f);
    }

private:
    float mExitX, mExitY;
    float mDirX,  mDirY;
};

// -------------------------------------------------------
// RegeneratingEnemy  — heals HP over time, purple circle / sprite
// -------------------------------------------------------
class RegeneratingEnemy : public Enemy
{
public:
    RegeneratingEnemy(int pathColsArr[], int pathRowsArr[], int pathCount,
                      sf::Texture* tex = nullptr)
        : Enemy(65.f, 200.f, GOLD_REGEN, pathColsArr, pathRowsArr, pathCount,
                tex, 16.f)
        , mRegenRate(8.f)
    {}

    void update(float dt) override
    {
        if (mAlive && mHp < mMaxHp)
        {
            mHp += mRegenRate * dt;
            if (mHp > mMaxHp) mHp = mMaxHp;
        }
        Enemy::update(dt);
    }

    void render(sf::RenderWindow& window) override
    {
        if (!drawSprite(window))
        {
            float r = mSpriteHalfSize;
            sf::CircleShape shape(r);
            shape.setOrigin(r, r);
            shape.setPosition(mX, mY);
            shape.setFillColor(sf::Color(148, 0, 211));
            shape.setOutlineColor(sf::Color::White);
            shape.setOutlineThickness(1.5f);
            window.draw(shape);
        }
        drawHpBar(window, mX, mY, mSpriteHalfSize, 4.f);
    }

private:
    float mRegenRate;
};
