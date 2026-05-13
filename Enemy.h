#pragma once
#include "Entity.h"
#include "Path.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// -------------------------------------------------------
// Abstract Enemy base — System B coordinate math.
//
// Position (mX, mY) is always the CELL CENTRE:
//   mX = col * 64 + 32
//   mY = row * 64 + MAP_OFFSET_Y + 32
//
// Sprite rules:
//   setOrigin(32, 32)   — centre pivot
//   setScale(0.75, 0.75) — fits inside path without overflow
//   setRotation(mFacingAngle) — faces direction of travel
//
// Drop shadow drawn before every sprite render.
// HP bar drawn above the sprite.
// -------------------------------------------------------
class Enemy : public Entity
{
public:
    Enemy(float speed, float maxHp, int goldValue,
          int pathColsArr[], int pathRowsArr[], int pathCount,
          sf::Texture* tex        = nullptr,
          float        drawRadius = 24.f)
        : mSpeed(speed)
        , mMaxHp(maxHp)
        , mHp(maxHp)
        , mGoldValue(goldValue)
        , mPathCount(pathCount)
        , mWaypointIndex(0)
        , mReachedExit(false)
        , mSlowTimer(0.f)
        , mSlowFactor(1.f)
        , mPoisonTimer(0.f)
        , mPoisonDps(0.f)
        , mHasTexture(false)
        , mSpriteHalfSize(drawRadius)
        , mFacingAngle(0.f)
    {
        for (int i = 0; i < pathCount && i < MAX_PATH_LEN; ++i)
        {
            mPathCols[i] = pathColsArr[i];
            mPathRows[i] = pathRowsArr[i];
        }

        // System B start position = centre of first path cell
        sf::Vector2f start = cellCenter(mPathCols[0], mPathRows[0]);
        mX = start.x;
        mY = start.y;

        if (tex)
        {
            mSprite.setTexture(*tex);
            // System B: fixed centre origin
            mSprite.setOrigin(32.f, 32.f);
            // Scale 0.75 so enemy fits inside path bounds
            mSprite.setScale(0.75f, 0.75f);
            mHasTexture = true;
        }
    }

    virtual ~Enemy() {}

    virtual void render(sf::RenderWindow& window) = 0;

    virtual void update(float dt) override
    {
        handleStatusEffects(dt);
        move(dt);
    }

    virtual void move(float dt)
    {
        if (mReachedExit || !mAlive) return;

        if (mWaypointIndex >= mPathCount)
        {
            mReachedExit = true;
            mAlive = false;
            return;
        }

        sf::Vector2f target = cellCenter(mPathCols[mWaypointIndex],
                                         mPathRows[mWaypointIndex]);
        float dx = target.x - mX;
        float dy = target.y - mY;
        float dist = std::sqrt(dx * dx + dy * dy);
        float effectiveSpeed = mSpeed * mSlowFactor;

        if (dist < effectiveSpeed * dt + 1.f)
        {
            mX = target.x;
            mY = target.y;
            ++mWaypointIndex;
            if (mWaypointIndex >= mPathCount)
            {
                mReachedExit = true;
                mAlive = false;
            }
        }
        else
        {
            mX += (dx / dist) * effectiveSpeed * dt;
            mY += (dy / dist) * effectiveSpeed * dt;
            // Face direction of movement
            mFacingAngle = std::atan2(dy, dx) * 180.f / 3.14159265f;
        }
    }

    virtual void takeDamage(float dmg)
    {
        mHp -= dmg;
        if (mHp <= 0.f) { mHp = 0.f; mAlive = false; }
    }

    void applySlow(float factor, float duration) { mSlowFactor = factor; mSlowTimer = duration; }
    void applyPoison(float dps, float duration)  { mPoisonDps = dps; mPoisonTimer = duration; }

    float getHp()          const { return mHp; }
    float getMaxHp()       const { return mMaxHp; }
    int   getGoldValue()   const { return mGoldValue; }
    bool  hasReachedExit() const { return mReachedExit; }

    float getProgress() const
    {
        if (mPathCount <= 0) return 0.f;
        return static_cast<float>(mWaypointIndex) / static_cast<float>(mPathCount);
    }

protected:
    static const int MAX_PATH_LEN = 512;

    float mSpeed, mMaxHp, mHp;
    int   mGoldValue;
    int   mPathCols[MAX_PATH_LEN];
    int   mPathRows[MAX_PATH_LEN];
    int   mPathCount, mWaypointIndex;
    bool  mReachedExit;

    float mSlowTimer, mSlowFactor;
    float mPoisonTimer, mPoisonDps;

    bool           mHasTexture;
    mutable sf::Sprite mSprite;      // mutable: const drawSprite() sets position/rotation
    float          mSpriteHalfSize;
    float          mFacingAngle;     // degrees, updated every move() call

    void handleStatusEffects(float dt)
    {
        if (mSlowTimer > 0.f)
        {
            mSlowTimer -= dt;
            if (mSlowTimer <= 0.f) { mSlowTimer = 0.f; mSlowFactor = 1.f; }
        }
        if (mPoisonTimer > 0.f)
        {
            mPoisonTimer -= dt;
            takeDamage(mPoisonDps * dt);
            if (mPoisonTimer <= 0.f) { mPoisonTimer = 0.f; mPoisonDps = 0.f; }
        }
    }

    // -------------------------------------------------------
    // drawSprite: shadow first, then real sprite on top.
    // Returns true → derived render() skips fallback shape.
    // -------------------------------------------------------
    bool drawSprite(sf::RenderWindow& window) const
    {
        if (!mHasTexture) return false;

        // Shadow: offset (+4, +4), semi-transparent black
        mSprite.setPosition(mX + 4.f, mY + 4.f);
        mSprite.setRotation(mFacingAngle);
        mSprite.setColor(sf::Color(0, 0, 0, 110));
        window.draw(mSprite);

        // Real sprite
        mSprite.setPosition(mX, mY);
        mSprite.setColor(sf::Color::White);
        window.draw(mSprite);
        return true;
    }

    // HP bar centred above sprite
    void drawHpBar(sf::RenderWindow& window, float x, float y, float halfW, float barH) const
    {
        float ratio = (mMaxHp > 0.f) ? (mHp / mMaxHp) : 0.f;
        float barY  = y - (mSpriteHalfSize * 0.75f) - barH - 6.f;
        float barW  = halfW * 2.f;

        sf::RectangleShape bg(sf::Vector2f(barW, barH));
        bg.setPosition(x - halfW, barY);
        bg.setFillColor(sf::Color(40, 0, 0, 200));
        window.draw(bg);

        if (ratio > 0.f)
        {
            sf::Uint8 r = static_cast<sf::Uint8>(255.f * (1.f - ratio));
            sf::Uint8 g = static_cast<sf::Uint8>(255.f * ratio);
            sf::RectangleShape fill(sf::Vector2f(barW * ratio, barH));
            fill.setPosition(x - halfW, barY);
            fill.setFillColor(sf::Color(r, g, 20));
            window.draw(fill);
        }
    }
};
