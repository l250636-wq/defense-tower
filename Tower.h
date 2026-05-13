#pragma once
#include "Entity.h"
#include "Enemy.h"
#include "Projectile.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// -------------------------------------------------------
// Abstract Tower base — System B coordinate math.
//
// Position (mX, mY) = cell centre = col*64+32, row*64+MAP_OFFSET_Y+32
// Both sprites use origin(32,32) so they rotate / sit
// perfectly centred on that point.
//
// Render order:
//   1. Base shadow  (offset +4,+4, alpha 110)
//   2. Base sprite  (no rotation)
//   3. Gun sprite   (rotated to mGunAngle)
//
// Both sprites are mutable so the const drawBody() can call
// setPosition / setRotation / setColor without compiler errors.
// -------------------------------------------------------
class Tower : public Entity
{
public:
    Tower(float x, float y,
          float range, float fireCooldown,
          float damage, int cost,
          sf::Color bodyColor,
          sf::Texture* baseTex = nullptr,
          sf::Texture* gunTex  = nullptr)
        : mRange(range)
        , mFireCooldown(fireCooldown)
        , mFireTimer(0.f)
        , mDamage(damage)
        , mCost(cost)
        , mBodyColor(bodyColor)
        , mProjectileSpeed(300.f)
        , mGunAngle(0.f)
        , mHasBaseSprite(false)
        , mHasGunSprite(false)
        , mCurrentTarget(nullptr)
    {
        // System B: position is the exact cell centre passed by Game::placeTower
        mX = x;
        mY = y;

        if (baseTex)
        {
            mBaseSprite.setTexture(*baseTex);
            sf::Vector2u sz = baseTex->getSize();
            // Origin = exact centre of source texture in texture-space pixels.
            // For 128x128 Kenney sprites this is (64,64), NOT (32,32).
            // Both base and gun MUST share the same pivot logic so they
            // align on the same screen point (mX, mY).
            mBaseSprite.setOrigin(sz.x / 2.f, sz.y / 2.f);
            mBaseSprite.setScale(
                (sz.x > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.x) : 1.f,
                (sz.y > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.y) : 1.f);
            mHasBaseSprite = true;
        }

        if (gunTex)
        {
            mGunSprite.setTexture(*gunTex);
            sf::Vector2u sz = gunTex->getSize();
            // Same rule: origin = centre of source texture in texture-space pixels.
            // After setScale the sprite is rendered at CELL_SIZE x CELL_SIZE on screen,
            // and it rotates around (mX,mY) which is the exact cell centre.
            mGunSprite.setOrigin(sz.x / 2.f, sz.y / 2.f);
            mGunSprite.setScale(
                (sz.x > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.x) : 1.f,
                (sz.y > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.y) : 1.f);
            mHasGunSprite = true;
        }
    }

    virtual ~Tower() {}

    // update() now takes the enemy array so it can find/verify
    // the target every single frame — this eliminates the flicker
    // caused by a stale mCurrentTarget pointer between shots.
    void update(float dt, Enemy** enemies, int enemyCount)
    {
        if (mFireTimer > 0.f) mFireTimer -= dt;

        // Rescan for the best live target every frame.
        // This keeps mGunAngle smoothly tracking without any jumps.
        findTarget(enemies, enemyCount);

        if (mCurrentTarget && mCurrentTarget->isAlive())
        {
            float dx = mCurrentTarget->getX() - mX;
            float dy = mCurrentTarget->getY() - mY;
            mGunAngle = std::atan2(dy, dx) * 180.f / 3.14159265f;
        }
    }

    // Keep old no-arg update() to satisfy Entity pure virtual — delegates to no-op
    void update(float /*dt*/) override { /* driven by the 3-arg overload above */ }

    virtual void attack(Enemy** enemies, int enemyCount,
                        Projectile** projArray, int& projCount, int projMax) = 0;

    virtual void render(sf::RenderWindow& window) override
    {
        drawBody(window);
    }

    void renderRange(sf::RenderWindow& window) const
    {
        sf::CircleShape rng(mRange);
        rng.setOrigin(mRange, mRange);
        rng.setPosition(mX, mY);
        rng.setFillColor(sf::Color(255, 255, 255, 18));
        rng.setOutlineColor(sf::Color(255, 255, 255, 70));
        rng.setOutlineThickness(1.f);
        window.draw(rng);
    }

    float getRange() const { return mRange; }
    int   getCost()  const { return mCost; }

protected:
    float     mRange;
    float     mFireCooldown;
    float     mFireTimer;
    float     mDamage;
    int       mCost;
    sf::Color mBodyColor;
    float     mProjectileSpeed;
    float     mGunAngle;

    bool               mHasBaseSprite;
    bool               mHasGunSprite;
    mutable sf::Sprite mBaseSprite;   // mutable: const drawBody sets position/rotation/color
    mutable sf::Sprite mGunSprite;    // mutable: const drawBody sets position/rotation

    Enemy* mCurrentTarget;

    Enemy* findTarget(Enemy** enemies, int count)
    {
        Enemy* best         = nullptr;
        float  bestProgress = -1.f;
        for (int i = 0; i < count; ++i)
        {
            Enemy* e = enemies[i];
            if (!e || !e->isAlive()) continue;
            float dx   = e->getX() - mX;
            float dy   = e->getY() - mY;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist <= mRange)
            {
                float prog = e->getProgress();
                if (prog > bestProgress) { bestProgress = prog; best = e; }
            }
        }
        mCurrentTarget = best;
        return best;
    }

    bool canFire()      const { return mFireTimer <= 0.f; }
    void resetFireTimer()     { mFireTimer = mFireCooldown; }

    void addProjectile(Projectile** arr, int& count, int maxCount, Projectile* p) const
    {
        if (count < maxCount) arr[count++] = p;
        else delete p;
    }

    // -------------------------------------------------------
    // drawBody:
    //   Layer 1 — base shadow  (offset +4,+4, alpha 110)
    //   Layer 2 — base sprite  (no rotation)
    //   Layer 3 — gun sprite   (rotated mGunAngle)
    //
    // Fallback coloured shapes when no textures loaded.
    // -------------------------------------------------------
    virtual void drawBody(sf::RenderWindow& window) const
    {
        // ---- Base shadow + base sprite ----
        if (mHasBaseSprite)
        {
            // Shadow
            mBaseSprite.setRotation(0.f);
            mBaseSprite.setPosition(mX + 4.f, mY + 4.f);
            mBaseSprite.setColor(sf::Color(0, 0, 0, 110));
            window.draw(mBaseSprite);

            // Real base
            mBaseSprite.setPosition(mX, mY);
            mBaseSprite.setColor(sf::Color::White);
            window.draw(mBaseSprite);
        }
        else
        {
            // Fallback: dark circle platform with shadow
            sf::CircleShape shadow(28.f);
            shadow.setOrigin(28.f, 28.f);
            shadow.setPosition(mX + 4.f, mY + 4.f);
            shadow.setFillColor(sf::Color(0, 0, 0, 110));
            window.draw(shadow);

            sf::CircleShape base(28.f);
            base.setOrigin(28.f, 28.f);
            base.setPosition(mX, mY);
            base.setFillColor(sf::Color(90, 90, 90));
            base.setOutlineColor(sf::Color(40, 40, 40));
            base.setOutlineThickness(2.f);
            window.draw(base);
        }

        // ---- Gun sprite (rotates toward target) ----
        if (mHasGunSprite)
        {
            mGunSprite.setPosition(mX, mY);
            mGunSprite.setRotation(mGunAngle);
            mGunSprite.setColor(sf::Color::White);
            window.draw(mGunSprite);
        }
        else
        {
            // Fallback: coloured barrel
            sf::RectangleShape barrel(sf::Vector2f(34.f, 10.f));
            barrel.setOrigin(5.f, 5.f);
            barrel.setPosition(mX, mY);
            barrel.setRotation(mGunAngle);
            barrel.setFillColor(mBodyColor);
            barrel.setOutlineColor(sf::Color::Black);
            barrel.setOutlineThickness(1.f);
            window.draw(barrel);
        }
    }
};
