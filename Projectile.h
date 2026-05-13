#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>

class Enemy;  // forward declare

// -------------------------------------------------------
// Projectile — System B entity.
// Origin (32,32), scale 0.3 so it looks like a small bullet.
// Sprite is mutable so render() (const) can set position/rotation.
// Drop-shadow drawn before the real sprite.
// -------------------------------------------------------
class Projectile
{
public:
    Projectile(float startX, float startY,
               Enemy*       target,
               float        speed,
               float        damage,
               sf::Color    fallbackColor,
               float        radius         = 5.f,
               bool         isSlow         = false,
               float        slowFactor     = 1.f,
               float        slowDuration   = 0.f,
               bool         isPoison       = false,
               float        poisonDps      = 0.f,
               float        poisonDuration = 0.f,
               sf::Texture* tex            = nullptr)
        : mX(startX), mY(startY)
        , mTarget(target)
        , mSpeed(speed)
        , mDamage(damage)
        , mFallbackColor(fallbackColor)
        , mRadius(radius)
        , mAlive(true)
        , mIsSlow(isSlow)
        , mSlowFactor(slowFactor)
        , mSlowDuration(slowDuration)
        , mIsPoison(isPoison)
        , mPoisonDps(poisonDps)
        , mPoisonDuration(poisonDuration)
        , mHasTexture(false)
        , mAngle(0.f)
    {
        if (tex)
        {
            mSprite.setTexture(*tex);
            // System B: origin exactly (32,32)
            mSprite.setOrigin(32.f, 32.f);
            // Scale down to bullet size: 0.3 × 64px source = ~19px diameter
            mSprite.setScale(0.3f, 0.3f);
            mHasTexture = true;
        }
    }

    void update(float dt)
    {
        if (!mAlive) return;

        if (!mTarget || !mTarget->isAlive())
        {
            mAlive = false;
            return;
        }

        float tx   = mTarget->getX();
        float ty   = mTarget->getY();
        float dx   = tx - mX;
        float dy   = ty - mY;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist < mSpeed * dt + 2.f)
        {
            mTarget->takeDamage(mDamage);
            if (mIsSlow)   mTarget->applySlow(mSlowFactor, mSlowDuration);
            if (mIsPoison) mTarget->applyPoison(mPoisonDps, mPoisonDuration);
            mAlive = false;
        }
        else
        {
            mX += (dx / dist) * mSpeed * dt;
            mY += (dy / dist) * mSpeed * dt;
            mAngle = std::atan2(dy, dx) * 180.f / 3.14159265f;
        }
    }

    void render(sf::RenderWindow& window) const
    {
        if (!mAlive) return;

        if (mHasTexture)
        {
            // Drop shadow: offset +4,+4, darkened
            mSprite.setPosition(mX + 4.f, mY + 4.f);
            mSprite.setRotation(mAngle);
            mSprite.setColor(sf::Color(0, 0, 0, 110));
            window.draw(mSprite);

            // Real bullet
            mSprite.setPosition(mX, mY);
            mSprite.setColor(sf::Color::White);
            window.draw(mSprite);
        }
        else
        {
            sf::CircleShape shape(mRadius);
            shape.setOrigin(mRadius, mRadius);
            shape.setPosition(mX, mY);
            shape.setFillColor(mFallbackColor);
            window.draw(shape);
        }
    }

    bool isAlive() const { return mAlive; }

private:
    float     mX, mY;
    Enemy*    mTarget;
    float     mSpeed;
    float     mDamage;
    sf::Color mFallbackColor;
    float     mRadius;
    bool      mAlive;

    bool  mIsSlow;
    float mSlowFactor;
    float mSlowDuration;

    bool  mIsPoison;
    float mPoisonDps;
    float mPoisonDuration;

    bool          mHasTexture;
    mutable sf::Sprite mSprite;   // mutable: const render() sets position/rotation/color
    float         mAngle;
};
