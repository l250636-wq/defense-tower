#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <iostream>

#include "Constants.h"
#include "Path.h"
#include "Entity.h"
#include "Enemy.h"
#include "EnemyTypes.h"
#include "Tower.h"
#include "TowerTypes.h"
#include "Projectile.h"
#include "WaveManager.h"
#include "MapRenderer.h"
#include "Sidebar.h"
#include "Menu.h"

enum class AppState { MainMenu, Playing, Paused, GameOver, YouWin };

class Game
{
public:
    Game();
    ~Game();
    void run();

private:
    sf::RenderWindow mWindow;
    sf::Font         mFont;
    sf::Clock        mClock;
    AppState         mAppState;

    MapRenderer mMapRenderer;
    WaveManager mWaveManager;
    Sidebar     mSidebar;
    Menu        mMenu;

    // -------------------------------------------------------
    // All 22 textures
    // -------------------------------------------------------
    // Map tiles
    sf::Texture mTexGrass;
    sf::Texture mTexPathH;
    sf::Texture mTexPathV;
    sf::Texture mTexPathC_TL;
    sf::Texture mTexPathC_TR;
    sf::Texture mTexPathC_BL;
    sf::Texture mTexPathC_BR;

    // Decorations
    sf::Texture mTexDecorTree;
    sf::Texture mTexDecorRock;
    sf::Texture mTexDecorBush;

    // Towers
    sf::Texture mTexTowerBase;
    sf::Texture mTexTowerCannon;
    sf::Texture mTexTowerSniper;
    sf::Texture mTexTowerMG;
    sf::Texture mTexTowerSlow;
    sf::Texture mTexTowerPoison;

    // Enemies
    sf::Texture mTexEnemyBasic;
    sf::Texture mTexEnemyFast;
    sf::Texture mTexEnemyTank;
    sf::Texture mTexEnemyFlying;
    sf::Texture mTexEnemyRegen;

    // Projectile
    sf::Texture mTexBullet;

    // -------------------------------------------------------
    // Path / map
    // -------------------------------------------------------
    MapType          mCurrentMapType;
    static const int MAX_PATH = 512;
    int  mPathCols[MAX_PATH];
    int  mPathRows[MAX_PATH];
    int  mPathCount;

    // Entity pools
    static const int MAX_ENEMIES = 256;
    Enemy*      mEnemies[MAX_ENEMIES];
    int         mEnemyCount;

    static const int MAX_TOWERS = 200;
    Tower*      mTowers[MAX_TOWERS];
    int         mTowerCount;
    bool        mTowerGrid[GRID_COLS][GRID_ROWS];

    static const int MAX_PROJ = 1024;
    Projectile* mProjectiles[MAX_PROJ];
    int         mProjCount;

    int mGold;
    int mLives;

    sf::Text mOverlayText;
    sf::Text mSubText;
    sf::Text mHudGold, mHudLives, mHudWave;

    void loadTextures();
    void startGame(MapType mapType);
    void resetGameState();

    void processEvents();
    void update(float dt);
    void render();

    void handleGameClick(int mx, int my);
    void placeTower(int col, int row, int towerType);
    Tower* createTower(int type, float x, float y);

    void updateEnemies(float dt);
    void updateTowers(float dt);
    void updateProjectiles(float dt);
    void cleanupDead();
    void checkWinLoseConditions();

    void renderTopBar();
    void renderGameOverlay();

    int towerCost(int type) const;
};
