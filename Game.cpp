#include "Game.h"

// ============================================================
// Constructor
// ============================================================
Game::Game()
    : mWindow(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT),
              "Defense Tower", sf::Style::Fullscreen)
    , mAppState(AppState::MainMenu)
    , mCurrentMapType(MapType::SShape)
    , mEnemyCount(0), mTowerCount(0), mProjCount(0)
    , mGold(STARTING_GOLD), mLives(STARTING_LIVES)
{
    mWindow.setFramerateLimit(60);

    if (!mFont.loadFromFile("C:/Windows/Fonts/arial.ttf"))
        if (!mFont.loadFromFile("arial.ttf"))
            std::cerr << "Warning: font not found.\n";

    for (int i = 0; i < MAX_ENEMIES; ++i) mEnemies[i]     = nullptr;
    for (int i = 0; i < MAX_TOWERS;  ++i) mTowers[i]      = nullptr;
    for (int i = 0; i < MAX_PROJ;    ++i) mProjectiles[i] = nullptr;
    for (int c = 0; c < GRID_COLS; ++c)
        for (int r = 0; r < GRID_ROWS; ++r)
            mTowerGrid[c][r] = false;

    loadTextures();

    // Pass tile textures to MapRenderer
    mMapRenderer.setTextures(&mTexGrass, &mTexPathH, &mTexPathV, &mTexPathC_TL);
    mMapRenderer.setCornerTextures(&mTexPathC_TL, &mTexPathC_TR,
                                   &mTexPathC_BL, &mTexPathC_BR);
    mMapRenderer.setDecorTextures(&mTexDecorTree, &mTexDecorRock, &mTexDecorBush);

    auto initHud = [&](sf::Text& t, unsigned sz, sf::Color col)
    { t.setFont(mFont); t.setCharacterSize(sz); t.setFillColor(col); };
    initHud(mHudGold,  28, sf::Color(255, 215, 0));
    initHud(mHudLives, 28, sf::Color(255, 80,  80));
    initHud(mHudWave,  28, sf::Color(160, 200, 255));

    mOverlayText.setFont(mFont);
    mOverlayText.setCharacterSize(100);
    mOverlayText.setStyle(sf::Text::Bold);
    mSubText.setFont(mFont);
    mSubText.setCharacterSize(32);
    mSubText.setFillColor(sf::Color::White);

    mMenu.init(mFont);
    mMenu.showMainMenu();
    mSidebar.init(mFont);
}

// ============================================================
// Destructor
// ============================================================
Game::~Game()
{
    for (int i = 0; i < MAX_ENEMIES; ++i) { delete mEnemies[i];     mEnemies[i]     = nullptr; }
    for (int i = 0; i < MAX_TOWERS;  ++i) { delete mTowers[i];      mTowers[i]      = nullptr; }
    for (int i = 0; i < MAX_PROJ;    ++i) { delete mProjectiles[i]; mProjectiles[i] = nullptr; }
}

// ============================================================
// loadTextures — all 22 assets
// ============================================================
void Game::loadTextures()
{
    // Map tiles
    mTexGrass      .loadFromFile("assets/sprites/grass.png");
    mTexPathH      .loadFromFile("assets/sprites/path_h.png");
    mTexPathV      .loadFromFile("assets/sprites/path_v.png");
    mTexPathC_TL   .loadFromFile("assets/sprites/path_c_tl.png");
    mTexPathC_TR   .loadFromFile("assets/sprites/path_c_tr.png");
    mTexPathC_BL   .loadFromFile("assets/sprites/path_c_bl.png");
    mTexPathC_BR   .loadFromFile("assets/sprites/path_c_br.png");

    // Decorations
    mTexDecorTree  .loadFromFile("assets/sprites/decor_tree.png");
    mTexDecorRock  .loadFromFile("assets/sprites/decor_rock.png");
    mTexDecorBush  .loadFromFile("assets/sprites/decor_bush.png");

    // Towers
    mTexTowerBase  .loadFromFile("assets/sprites/tower_base.png");
    mTexTowerCannon.loadFromFile("assets/sprites/tower_cannon.png");
    mTexTowerSniper.loadFromFile("assets/sprites/tower_sniper.png");
    mTexTowerMG    .loadFromFile("assets/sprites/tower_mg.png");
    mTexTowerSlow  .loadFromFile("assets/sprites/tower_slow.png");
    mTexTowerPoison.loadFromFile("assets/sprites/tower_poison.png");

    // Enemies
    mTexEnemyBasic .loadFromFile("assets/sprites/enemy_basic.png");
    mTexEnemyFast  .loadFromFile("assets/sprites/enemy_fast.png");
    mTexEnemyTank  .loadFromFile("assets/sprites/enemy_tank.png");
    mTexEnemyFlying.loadFromFile("assets/sprites/enemy_flying.png");
    mTexEnemyRegen .loadFromFile("assets/sprites/enemy_regen.png");

    // Projectile
    mTexBullet     .loadFromFile("assets/sprites/bullet.png");

    // Smooth on everything
    mTexGrass      .setSmooth(true); mTexPathH      .setSmooth(true);
    mTexPathV      .setSmooth(true); mTexPathC_TL   .setSmooth(true);
    mTexPathC_TR   .setSmooth(true); mTexPathC_BL   .setSmooth(true);
    mTexPathC_BR   .setSmooth(true); mTexDecorTree  .setSmooth(true);
    mTexDecorRock  .setSmooth(true); mTexDecorBush  .setSmooth(true);
    mTexTowerBase  .setSmooth(true); mTexTowerCannon.setSmooth(true);
    mTexTowerSniper.setSmooth(true); mTexTowerMG    .setSmooth(true);
    mTexTowerSlow  .setSmooth(true); mTexTowerPoison.setSmooth(true);
    mTexEnemyBasic .setSmooth(true); mTexEnemyFast  .setSmooth(true);
    mTexEnemyTank  .setSmooth(true); mTexEnemyFlying.setSmooth(true);
    mTexEnemyRegen .setSmooth(true); mTexBullet     .setSmooth(true);
}

// ============================================================
// startGame
// ============================================================
void Game::startGame(MapType mapType)
{
    mCurrentMapType = mapType;
    resetGameState();
    mMapRenderer.setMapType(mapType);
    getPathCells(mPathCols, mPathRows, mPathCount, mapType);
    mWaveManager.setPath(mPathCols, mPathRows, mPathCount);
    mMenu.hide();
    mAppState = AppState::Playing;
}

// ============================================================
// resetGameState
// ============================================================
void Game::resetGameState()
{
    for (int i = 0; i < MAX_ENEMIES; ++i) { delete mEnemies[i];     mEnemies[i]     = nullptr; }
    for (int i = 0; i < MAX_TOWERS;  ++i) { delete mTowers[i];      mTowers[i]      = nullptr; }
    for (int i = 0; i < MAX_PROJ;    ++i) { delete mProjectiles[i]; mProjectiles[i] = nullptr; }
    mEnemyCount = mTowerCount = mProjCount = 0;

    for (int c = 0; c < GRID_COLS; ++c)
        for (int r = 0; r < GRID_ROWS; ++r)
            mTowerGrid[c][r] = false;

    mGold  = STARTING_GOLD;
    mLives = STARTING_LIVES;
    mWaveManager = WaveManager();
    mSidebar.clearSelection();
}

// ============================================================
// Main loop
// ============================================================
void Game::run()
{
    while (mWindow.isOpen())
    {
        float dt = mClock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        processEvents();
        update(dt);
        render();
    }
}

// ============================================================
// Events
// ============================================================
void Game::processEvents()
{
    sf::Event ev;
    while (mWindow.pollEvent(ev))
    {
        if (ev.type == sf::Event::Closed) mWindow.close();

        if (mMenu.isVisible())
        {
            MenuResult res = mMenu.handleEvent(ev);
            switch (res)
            {
            case MenuResult::StartSShape: startGame(MapType::SShape); break;
            case MenuResult::StartZigZag: startGame(MapType::ZigZag); break;
            case MenuResult::StartSpiral: startGame(MapType::Spiral); break;
            case MenuResult::Resume:      mMenu.hide(); mAppState = AppState::Playing; break;
            case MenuResult::NewGame:     mMenu.showMainMenu(); mAppState = AppState::MainMenu; break;
            case MenuResult::Exit:        mWindow.close(); break;
            default: break;
            }
            continue;
        }

        if (ev.type == sf::Event::KeyPressed)
        {
            if (ev.key.code == sf::Keyboard::Escape)
            {
                if (mAppState == AppState::Playing)
                    { mAppState = AppState::Paused; mMenu.showPauseMenu(); }
                else if (mAppState == AppState::GameOver || mAppState == AppState::YouWin)
                    { mAppState = AppState::MainMenu; mMenu.showMainMenu(); }
            }
            if (ev.key.code == sf::Keyboard::Space && mAppState == AppState::Playing)
            {
                bool anyAlive = false;
                for (int i = 0; i < mEnemyCount; ++i)
                    if (mEnemies[i] && mEnemies[i]->isAlive()) { anyAlive = true; break; }
                if (!anyAlive && !mWaveManager.isWaveActive())
                    mWaveManager.startNextWave();
            }
        }

        if (ev.type == sf::Event::MouseButtonPressed &&
            ev.mouseButton.button == sf::Mouse::Left &&
            mAppState == AppState::Playing)
            handleGameClick(ev.mouseButton.x, ev.mouseButton.y);
    }
}

// ============================================================
// Update
// ============================================================
void Game::update(float dt)
{
    mMenu.update(dt);
    if (mAppState != AppState::Playing) return;

    sf::Texture* enemyTextures[5] = {
        &mTexEnemyBasic, &mTexEnemyFast, &mTexEnemyTank,
        &mTexEnemyFlying, &mTexEnemyRegen
    };
    mWaveManager.setEnemyTextures(enemyTextures);
    mWaveManager.update(dt, mEnemies, mEnemyCount, MAX_ENEMIES);

    updateEnemies(dt);
    updateTowers(dt);
    updateProjectiles(dt);
    cleanupDead();
    checkWinLoseConditions();

    sf::Vector2i mpos = sf::Mouse::getPosition(mWindow);
    mSidebar.update(mpos, mGold, mLives,
                    mWaveManager.getCurrentWave(),
                    mWaveManager.isWaveActive());
}

// ============================================================
// handleGameClick
// ============================================================
void Game::handleGameClick(int mx, int my)
{
    int clicked = mSidebar.handleClick(sf::Vector2i(mx, my));
    if (clicked >= 0) return;

    if (mx >= MAP_WIDTH || my < MAP_OFFSET_Y) return;

    int col, row;
    MapRenderer::worldToGrid(static_cast<float>(mx),
                              static_cast<float>(my), col, row);

    if (col < 0 || col >= GRID_COLS || row < 0 || row >= GRID_ROWS) return;
    if (mMapRenderer.isPathCell(col, row)) return;
    if (mTowerGrid[col][row]) return;

    int sel = mSidebar.getSelectedTower();
    if (sel < 0) return;

    placeTower(col, row, sel);
}

// ============================================================
// placeTower — System B: cell centre = col*64+32, row*64+MAP_OFFSET_Y+32
// ============================================================
void Game::placeTower(int col, int row, int towerType)
{
    int cost = towerCost(towerType);
    if (mGold < cost || mTowerCount >= MAX_TOWERS) return;

    float cx = static_cast<float>(col * CELL_SIZE) + 32.f;
    float cy = static_cast<float>(MAP_OFFSET_Y + row * CELL_SIZE) + 32.f;

    Tower* t = createTower(towerType, cx, cy);
    if (!t) return;

    mTowers[mTowerCount++] = t;
    mTowerGrid[col][row]   = true;
    mGold -= cost;
}

Tower* Game::createTower(int type, float x, float y)
{
    sf::Texture* base = &mTexTowerBase;
    switch (type)
    {
    case 0: return new CannonTower    (x, y, base, &mTexTowerCannon);
    case 1: return new SniperTower    (x, y, base, &mTexTowerSniper);
    case 2: return new MachineGunTower(x, y, base, &mTexTowerMG);
    case 3: return new SlowTower      (x, y, base, &mTexTowerSlow);
    case 4: return new PoisonTower    (x, y, base, &mTexTowerPoison);
    default: return nullptr;
    }
}

int Game::towerCost(int type) const
{
    switch (type)
    { case 0: return COST_CANNON; case 1: return COST_SNIPER;
      case 2: return COST_MACHINEGUN; case 3: return COST_SLOW;
      case 4: return COST_POISON; default: return 9999; }
}

// ============================================================
// Entity updates (logic UNCHANGED)
// ============================================================
void Game::updateEnemies(float dt)
{
    for (int i = 0; i < mEnemyCount; ++i)
        if (mEnemies[i] && mEnemies[i]->isAlive())
            mEnemies[i]->update(dt);
}
void Game::updateTowers(float dt)
{
    for (int i = 0; i < mTowerCount; ++i)
    {
        if (!mTowers[i]) continue;
        // Pass enemy array so tower rescans for live target every frame —
        // this keeps the gun angle smooth with no flickering between shots.
        mTowers[i]->update(dt, mEnemies, mEnemyCount);
        mTowers[i]->attack(mEnemies, mEnemyCount, mProjectiles, mProjCount, MAX_PROJ);
    }
}
void Game::updateProjectiles(float dt)
{
    for (int i = 0; i < mProjCount; ++i)
        if (mProjectiles[i] && mProjectiles[i]->isAlive())
            mProjectiles[i]->update(dt);
}

void Game::cleanupDead()
{
    for (int i = 0; i < mEnemyCount; ++i)
    {
        Enemy* e = mEnemies[i];
        if (!e || e->isAlive()) continue;
        if (e->hasReachedExit()) { --mLives; if (mLives < 0) mLives = 0; }
        else mGold += e->getGoldValue();
        delete e;
        mEnemies[i] = mEnemies[--mEnemyCount];
        mEnemies[mEnemyCount] = nullptr;
        --i;
    }
    for (int i = 0; i < mProjCount; ++i)
    {
        if (!mProjectiles[i] || mProjectiles[i]->isAlive()) continue;
        delete mProjectiles[i];
        mProjectiles[i] = mProjectiles[--mProjCount];
        mProjectiles[mProjCount] = nullptr;
        --i;
    }
}

void Game::checkWinLoseConditions()
{
    auto centreText = [](sf::Text& t, float cx, float cy)
    {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.width / 2.f, b.height / 2.f);
        t.setPosition(cx, cy);
    };

    if (mLives <= 0 && mAppState == AppState::Playing)
    {
        mAppState = AppState::GameOver;
        mOverlayText.setString("GAME OVER");
        mOverlayText.setFillColor(sf::Color(220, 30, 30));
        centreText(mOverlayText, WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f - 60.f);
        mSubText.setString("All lives lost.  Press ESC to return to menu.");
        centreText(mSubText, WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f + 40.f);
        return;
    }
    if (mWaveManager.allWavesDone() && mAppState == AppState::Playing)
    {
        bool anyAlive = false;
        for (int i = 0; i < mEnemyCount; ++i)
            if (mEnemies[i] && mEnemies[i]->isAlive()) { anyAlive = true; break; }
        if (!anyAlive)
        {
            mAppState = AppState::YouWin;
            mOverlayText.setString("YOU WIN!");
            mOverlayText.setFillColor(sf::Color(50, 220, 50));
            centreText(mOverlayText, WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f - 60.f);
            mSubText.setString("All waves cleared!  Press ESC to return to menu.");
            centreText(mSubText, WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f + 40.f);
        }
    }
}

// ============================================================
// Render — strict 8-layer Z-order
// ============================================================
void Game::render()
{
    mWindow.clear(sf::Color(10, 10, 18));

    if (mAppState == AppState::MainMenu)
    {
        mMenu.render(mWindow);
        mWindow.display();
        return;
    }

    // Layer 1-4: handled inside MapRenderer::render()
    //   1. Grass tiles
    //   2. Decorations + shadows
    //   3. Path tiles (auto-tiled)
    //   4. Entry/exit markers
    mMapRenderer.render(mWindow, mSidebar.getSelectedTower(), mTowerGrid);

    // Layer 5: HUD top bar (drawn after map so it sits above the map area)
    renderTopBar();

    // Layer 6: Tower bases + shadows (base sprite only, gun drawn in Layer 8)
    // NOTE: Tower::render() draws both base and gun together for simplicity.
    // If you need strict separation, split Tower::render() into renderBase()
    // and renderGun() and call them in separate loops here.
    for (int i = 0; i < mTowerCount; ++i)
        if (mTowers[i]) mTowers[i]->render(mWindow);

    // Layer 7: Enemies + shadows, rotated to face waypoints
    for (int i = 0; i < mEnemyCount; ++i)
        if (mEnemies[i] && mEnemies[i]->isAlive())
            mEnemies[i]->render(mWindow);

    // Layer 8: Projectiles (smallest elements, drawn on top of everything)
    for (int i = 0; i < mProjCount; ++i)
        if (mProjectiles[i]) mProjectiles[i]->render(mWindow);

    // Layer 9: Sidebar UI
    mSidebar.render(mWindow);

    // Layer 10: Full-screen overlays (game over / win / pause)
    if (mAppState == AppState::GameOver || mAppState == AppState::YouWin)
        renderGameOverlay();
    if (mAppState == AppState::Paused)
        mMenu.render(mWindow);

    mWindow.display();
}

void Game::renderTopBar()
{
    sf::RectangleShape bar(sf::Vector2f(
        static_cast<float>(MAP_WIDTH), static_cast<float>(HUD_HEIGHT)));
    bar.setFillColor(sf::Color(15, 15, 30, 230));
    bar.setPosition(0.f, 0.f);
    mWindow.draw(bar);

    sf::RectangleShape line(sf::Vector2f(static_cast<float>(MAP_WIDTH), 2.f));
    line.setPosition(0.f, static_cast<float>(HUD_HEIGHT - 2));
    line.setFillColor(sf::Color(60, 60, 100));
    mWindow.draw(line);

    std::string wStr = "Wave: " + std::to_string(mWaveManager.getCurrentWave())
                     + " / " + std::to_string(TOTAL_WAVES);
    if (mWaveManager.isWaveActive()) wStr += "  [ACTIVE]";
    else if (mWaveManager.getCurrentWave() < TOTAL_WAVES) wStr += "  [SPACE = Start]";

    mHudGold .setString("Gold: "  + std::to_string(mGold));
    mHudLives.setString("Lives: " + std::to_string(mLives));
    mHudWave .setString(wStr);

    mHudGold .setPosition(20.f,  16.f);
    mHudLives.setPosition(260.f, 16.f);
    mHudWave .setPosition(520.f, 16.f);

    mWindow.draw(mHudGold);
    mWindow.draw(mHudLives);
    mWindow.draw(mHudWave);
}

void Game::renderGameOverlay()
{
    sf::RectangleShape ov(sf::Vector2f(
        static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    ov.setFillColor(sf::Color(0, 0, 0, 175));
    mWindow.draw(ov);
    mWindow.draw(mOverlayText);
    mWindow.draw(mSubText);
}
