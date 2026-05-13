#pragma once
#include "EnemyTypes.h"
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <cstdlib>

// -------------------------------------------------------
// WaveManager: manages 5 progressive waves.
// Now stores a pointer to Game's enemy texture array so
// each spawned enemy gets the correct sf::Texture*.
// -------------------------------------------------------
class WaveManager
{
public:
    WaveManager()
        : mCurrentWave(0)
        , mWaveActive(false)
        , mSpawnTimer(0.f)
        , mSpawnInterval(0.8f)
        , mSpawnIndex(0)
        , mTotalToSpawn(0)
        , mPathCols(nullptr)
        , mPathRows(nullptr)
        , mPathCount(0)
    {
        for (int i = 0; i < MAX_QUEUE; ++i) mSpawnQueue[i] = 0;

        // Default: no textures (shapes fallback)
        for (int i = 0; i < 5; ++i) mEnemyTextures[i] = nullptr;
    }

    void setPath(int* cols, int* rows, int count)
    {
        mPathCols  = cols;
        mPathRows  = rows;
        mPathCount = count;
    }

    // Call from Game::update() each frame before update()
    // texArray must point to exactly 5 sf::Texture* in order:
    // [0]=Basic [1]=Fast [2]=Tank [3]=Flying [4]=Regen
    void setEnemyTextures(sf::Texture* texArray[5])
    {
        for (int i = 0; i < 5; ++i)
            mEnemyTextures[i] = texArray[i];
    }

    bool startNextWave()
    {
        if (mWaveActive)              return false;
        if (mCurrentWave >= TOTAL_WAVES) return false;

        ++mCurrentWave;
        buildWaveQueue(mCurrentWave);
        mWaveActive = true;
        mSpawnIndex = 0;
        mSpawnTimer = 0.f;
        return true;
    }

    void update(float dt, Enemy** enemyArr, int& enemyCount, int maxEnemies)
    {
        if (!mWaveActive) return;

        mSpawnTimer += dt;
        if (mSpawnTimer >= mSpawnInterval)
        {
            mSpawnTimer = 0.f;
            if (mSpawnIndex < mTotalToSpawn && enemyCount < maxEnemies)
            {
                Enemy* e = createEnemy(mSpawnQueue[mSpawnIndex]);
                if (e) enemyArr[enemyCount++] = e;
                ++mSpawnIndex;
            }
        }

        if (mSpawnIndex >= mTotalToSpawn)
            mWaveActive = false;
    }

    bool isWaveActive()   const { return mWaveActive; }
    int  getCurrentWave() const { return mCurrentWave; }
    bool allWavesDone()   const { return mCurrentWave >= TOTAL_WAVES && !mWaveActive; }
    bool isSpawningDone() const { return mSpawnIndex >= mTotalToSpawn; }

private:
    static const int MAX_QUEUE = 60;

    int   mCurrentWave;
    bool  mWaveActive;
    float mSpawnTimer;
    float mSpawnInterval;
    int   mSpawnIndex;
    int   mTotalToSpawn;

    int   mSpawnQueue[MAX_QUEUE];

    int*  mPathCols;
    int*  mPathRows;
    int   mPathCount;

    // Texture pointers — set by Game each frame via setEnemyTextures()
    sf::Texture* mEnemyTextures[5];

    void buildWaveQueue(int waveNum)
    {
        mTotalToSpawn = 0;
        switch (waveNum)
        {
        case 1:
            addToQueue(0, 8);
            mSpawnInterval = 0.9f;
            break;
        case 2:
            addToQueue(0, 6); addToQueue(1, 4);
            mSpawnInterval = 0.8f;
            break;
        case 3:
            addToQueue(0, 5); addToQueue(1, 3); addToQueue(2, 2);
            mSpawnInterval = 0.75f;
            break;
        case 4:
            addToQueue(0, 4); addToQueue(1, 4); addToQueue(2, 2);
            addToQueue(3, 3); addToQueue(4, 2);
            mSpawnInterval = 0.65f;
            break;
        case 5:
            addToQueue(0, 5); addToQueue(1, 5); addToQueue(2, 4);
            addToQueue(3, 4); addToQueue(4, 4);
            mSpawnInterval = 0.55f;
            break;
        default: break;
        }
    }

    void addToQueue(int type, int count)
    {
        for (int i = 0; i < count && mTotalToSpawn < MAX_QUEUE; ++i)
            mSpawnQueue[mTotalToSpawn++] = type;
    }

    Enemy* createEnemy(int type) const
    {
        if (!mPathCols || !mPathRows || mPathCount <= 0) return nullptr;

        sf::Texture* tex = (type >= 0 && type < 5) ? mEnemyTextures[type] : nullptr;

        switch (type)
        {
        case 0: return new BasicEnemy       (mPathCols, mPathRows, mPathCount, tex);
        case 1: return new FastEnemy        (mPathCols, mPathRows, mPathCount, tex);
        case 2: return new TankEnemy        (mPathCols, mPathRows, mPathCount, tex);
        case 3: return new FlyingEnemy      (mPathCols, mPathRows, mPathCount, tex);
        case 4: return new RegeneratingEnemy(mPathCols, mPathRows, mPathCount, tex);
        default: return nullptr;
        }
    }
};
