#pragma once
#include "Tower.h"
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// Each concrete tower forwards (baseTex, gunTex) straight to Tower base.
// All gameplay values (range, damage, cooldown, costs) are unchanged.

// -------------------------------------------------------
// CannonTower
// -------------------------------------------------------
class CannonTower : public Tower
{
public:
    CannonTower(float x, float y,
                sf::Texture* baseTex = nullptr,
                sf::Texture* gunTex  = nullptr)
        : Tower(x, y, 120.f, 2.0f, 80.f, COST_CANNON,
                sf::Color(220, 100, 20), baseTex, gunTex)
    {
        mProjectileSpeed = 250.f;
    }

    void attack(Enemy** enemies, int enemyCount,
                Projectile** projArray, int& projCount, int projMax) override
    {
        if (!canFire()) return;
        Enemy* target = findTarget(enemies, enemyCount);
        if (!target) return;

        addProjectile(projArray, projCount, projMax,
            new Projectile(mX, mY, target,
                           mProjectileSpeed, mDamage,
                           sf::Color(255, 140, 0), 7.f));
        resetFireTimer();
    }

    void drawBody(sf::RenderWindow& window) const override
    {
        // Always delegate to Tower::drawBody.
        // Tower::drawBody handles each layer independently:
        //   - base sprite if loaded, else fallback circle
        //   - gun sprite if loaded, else fallback barrel
        // The old (mHasBaseSprite || mHasGunSprite) guard was wrong:
        // if ONLY base loaded and gun failed, it called Tower::drawBody
        // which drew base fine but showed NO gun fallback — cannon disappeared.
        Tower::drawBody(window);
    }
};

// -------------------------------------------------------
// SniperTower
// -------------------------------------------------------
class SniperTower : public Tower
{
public:
    SniperTower(float x, float y,
                sf::Texture* baseTex = nullptr,
                sf::Texture* gunTex  = nullptr)
        : Tower(x, y, 280.f, 2.5f, 120.f, COST_SNIPER,
                sf::Color(30, 60, 150), baseTex, gunTex)
    {
        mProjectileSpeed = 500.f;
    }

    void attack(Enemy** enemies, int enemyCount,
                Projectile** projArray, int& projCount, int projMax) override
    {
        if (!canFire()) return;
        Enemy* target = findTarget(enemies, enemyCount);
        if (!target) return;

        addProjectile(projArray, projCount, projMax,
            new Projectile(mX, mY, target,
                           mProjectileSpeed, mDamage,
                           sf::Color(100, 149, 237), 4.f));
        resetFireTimer();
    }

    void drawBody(sf::RenderWindow& window) const override
    {
        Tower::drawBody(window);
    }
};

// -------------------------------------------------------
// MachineGunTower
// -------------------------------------------------------
class MachineGunTower : public Tower
{
public:
    MachineGunTower(float x, float y,
                    sf::Texture* baseTex = nullptr,
                    sf::Texture* gunTex  = nullptr)
        : Tower(x, y, 100.f, 0.2f, 12.f, COST_MACHINEGUN,
                sf::Color(34, 139, 34), baseTex, gunTex)
    {
        mProjectileSpeed = 400.f;
    }

    void attack(Enemy** enemies, int enemyCount,
                Projectile** projArray, int& projCount, int projMax) override
    {
        if (!canFire()) return;
        Enemy* target = findTarget(enemies, enemyCount);
        if (!target) return;

        addProjectile(projArray, projCount, projMax,
            new Projectile(mX, mY, target,
                           mProjectileSpeed, mDamage,
                           sf::Color(144, 238, 144), 3.f));
        resetFireTimer();
    }

    void drawBody(sf::RenderWindow& window) const override
    {
        Tower::drawBody(window);
    }
};

// -------------------------------------------------------
// SlowTower — AoE pulse, no projectile, just a sprite or ring
// -------------------------------------------------------
class SlowTower : public Tower
{
public:
    SlowTower(float x, float y,
              sf::Texture* baseTex = nullptr,
              sf::Texture* gunTex  = nullptr)
        : Tower(x, y, 110.f, 1.5f, 5.f, COST_SLOW,
                sf::Color(0, 200, 200), baseTex, gunTex)
    {}

    void attack(Enemy** enemies, int enemyCount,
                Projectile** projArray, int& projCount, int projMax) override
    {
        if (!canFire()) return;
        findTarget(enemies, enemyCount);  // keep gun rotation updated

        for (int i = 0; i < enemyCount; ++i)
        {
            Enemy* e = enemies[i];
            if (!e || !e->isAlive()) continue;
            float dx   = e->getX() - mX;
            float dy   = e->getY() - mY;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist <= mRange) { e->applySlow(0.4f, 1.8f); e->takeDamage(mDamage); }
        }
        resetFireTimer();
    }

    void drawBody(sf::RenderWindow& window) const override
    {
        Tower::drawBody(window);
    }
};

// -------------------------------------------------------
// PoisonTower — DoT projectiles, purple hexagon
// -------------------------------------------------------
class PoisonTower : public Tower
{
public:
    PoisonTower(float x, float y,
                sf::Texture* baseTex = nullptr,
                sf::Texture* gunTex  = nullptr)
        : Tower(x, y, 130.f, 1.2f, 10.f, COST_POISON,
                sf::Color(128, 0, 128), baseTex, gunTex)
    {
        mProjectileSpeed = 220.f;
    }

    void attack(Enemy** enemies, int enemyCount,
                Projectile** projArray, int& projCount, int projMax) override
    {
        if (!canFire()) return;
        Enemy* target = findTarget(enemies, enemyCount);
        if (!target) return;

        addProjectile(projArray, projCount, projMax,
            new Projectile(mX, mY, target,
                           mProjectileSpeed, mDamage,
                           sf::Color(180, 80, 220), 6.f,
                           false, 1.f, 0.f,
                           true, 15.f, 3.f));
        resetFireTimer();
    }

    void drawBody(sf::RenderWindow& window) const override
    {
        Tower::drawBody(window);
    }
};
