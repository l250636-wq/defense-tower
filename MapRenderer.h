#pragma once
#include <SFML/Graphics.hpp>
#include <cstdlib>
#include "Constants.h"
#include "Path.h"

// -------------------------------------------------------
// MapRenderer — 8-layer Kenney 2.5D renderer
//
// COORDINATE SYSTEMS:
//   System A (tiles):    origin(0,0),   pos = (col*64, MAP_OFFSET_Y+row*64)
//   System B (entities): origin(32,32), pos = cell centre (set by Game, not here)
//
// RENDER LAYERS (in order):
//   1. Grass tiles        — System A, every cell
//   2. Decorations+shadow — System A, scattered on non-path cells
//   3. Path tiles         — System A, auto-tiled (H/V/4 corners), no rotation
//   4. Entry/exit markers
//
// Towers, enemies, projectiles, sidebar and HUD are drawn by
// Game::render() AFTER MapRenderer::render() returns so they
// sit on top of the map.
//
// PATH AUTO-TILING (no rotation ever):
//   prev.col == next.col  → vertical straight   (mTexPathV)
//   prev.row == next.row  → horizontal straight (mTexPathH)
//   both change          → corner, one of 4 textures
//
// CORNER SELECTION by entry→exit direction vectors:
//   right→down or down←left  : C_BR (┐)
//   right→up   or up←left    : C_TR (┘)
//   left→down  or down←right : C_BL (┌)
//   left→up    or up←right   : C_TL (└)
// -------------------------------------------------------
class MapRenderer
{
public:
    MapRenderer()
        : mTexGrass(nullptr)
        , mTexPathH(nullptr), mTexPathV(nullptr)
        , mTexPathC_TL(nullptr), mTexPathC_TR(nullptr)
        , mTexPathC_BL(nullptr), mTexPathC_BR(nullptr)
        , mTexDecorTree(nullptr), mTexDecorRock(nullptr), mTexDecorBush(nullptr)
        , mMapType(MapType::SShape)
        , mWaypointCount(0)
    {
        buildPathGrid(mPathGrid, mMapType);
        buildWaypointList();
        buildDecorGrid();
    }

    // -------------------------------------------------------
    // Called from Game constructor / loadTextures()
    // -------------------------------------------------------
    void setTextures(sf::Texture* grass,
                     sf::Texture* pathH, sf::Texture* pathV,
                     sf::Texture* pathC)          // pathC used for all 4 corners if distinct ones not set
    {
        mTexGrass    = grass;
        mTexPathH    = pathH;
        mTexPathV    = pathV;
        mTexPathC_TL = pathC;
        mTexPathC_TR = pathC;
        mTexPathC_BL = pathC;
        mTexPathC_BR = pathC;
    }

    // Distinct corner textures (call after setTextures)
    void setCornerTextures(sf::Texture* tl, sf::Texture* tr,
                           sf::Texture* bl, sf::Texture* br)
    {
        mTexPathC_TL = tl;
        mTexPathC_TR = tr;
        mTexPathC_BL = bl;
        mTexPathC_BR = br;
    }

    // Decoration textures (call after setTextures)
    void setDecorTextures(sf::Texture* tree, sf::Texture* rock, sf::Texture* bush)
    {
        mTexDecorTree = tree;
        mTexDecorRock = rock;
        mTexDecorBush = bush;
    }

    void setMapType(MapType t)
    {
        mMapType = t;
        buildPathGrid(mPathGrid, t);
        buildWaypointList();
        buildDecorGrid();   // regenerate decorations for new map
    }

    MapType getMapType() const { return mMapType; }

    bool isPathCell(int col, int row) const
    {
        if (col < 0 || col >= GRID_COLS || row < 0 || row >= GRID_ROWS) return false;
        return mPathGrid[col][row];
    }

    static void worldToGrid(float wx, float wy, int& col, int& row)
    {
        col = static_cast<int>(wx)               / CELL_SIZE;
        row = static_cast<int>(wy - MAP_OFFSET_Y) / CELL_SIZE;
    }

    // -------------------------------------------------------
    // render — called every frame from Game::render()
    // towerGrid passed so placed-tower cells can be tinted
    // -------------------------------------------------------
    void render(sf::RenderWindow& window,
                int  /*selectedTower*/,
                bool towerGrid[GRID_COLS][GRID_ROWS]) const
    {
        // ===================================================
        // LAYER 1 — Seamless grass across every cell
        // ===================================================
        for (int r = 0; r < GRID_ROWS; ++r)
            for (int c = 0; c < GRID_COLS; ++c)
                drawTileA(window, mTexGrass,
                          static_cast<float>(c * CELL_SIZE),
                          static_cast<float>(MAP_OFFSET_Y + r * CELL_SIZE),
                          sf::Color(72, 130, 60));

        // ===================================================
        // LAYER 2 — Environmental decorations with shadows
        // Only on non-path, non-tower cells
        // ===================================================
        for (int r = 0; r < GRID_ROWS; ++r)
        {
            for (int c = 0; c < GRID_COLS; ++c)
            {
                if (mPathGrid[c][r]) continue;
                if (towerGrid[c][r]) continue;

                int decor = mDecorGrid[c][r];
                if (decor == 0) continue;

                sf::Texture* dtex = nullptr;
                if      (decor == 1) dtex = mTexDecorTree;
                else if (decor == 2) dtex = mTexDecorRock;
                else if (decor == 3) dtex = mTexDecorBush;

                if (!dtex) continue;

                float px = static_cast<float>(c * CELL_SIZE);
                float py = static_cast<float>(MAP_OFFSET_Y + r * CELL_SIZE);

                drawTileAShadow(window, *dtex, px, py);   // shadow (+4,+4)
                drawTileA(window, dtex, px, py, sf::Color(72, 130, 60));
            }
        }

        // ===================================================
        // LAYER 3 — Auto-tiled path (no rotation, no atan2)
        // ===================================================
        for (int i = 0; i < mWaypointCount; ++i)
        {
            int col = mPathCols[i];
            int row = mPathRows[i];

            float px = static_cast<float>(col * CELL_SIZE);
            float py = static_cast<float>(MAP_OFFSET_Y + row * CELL_SIZE);

            // Safe neighbour indices (clamped at endpoints)
            int pi = (i > 0)                  ? i - 1 : 0;
            int ni = (i < mWaypointCount - 1) ? i + 1 : mWaypointCount - 1;

            int pCol = mPathCols[pi], pRow = mPathRows[pi];
            int nCol = mPathCols[ni], nRow = mPathRows[ni];

            sf::Texture* tex = classifyPathTile(col, row,
                                                pCol, pRow,
                                                nCol, nRow);

            drawTileA(window, tex, px, py, sf::Color(194, 154, 90));
        }

        // ===================================================
        // LAYER 4 — Entry (green) / Exit (red) markers
        // ===================================================
        if (mWaypointCount > 0)
        {
            drawMarker(window, mPathCols[0], mPathRows[0], sf::Color(0, 220, 60));
            drawMarker(window, mPathCols[mWaypointCount-1],
                               mPathRows[mWaypointCount-1], sf::Color(220, 40, 40));
        }
    }

private:
    // -------------------------------------------------------
    // Data
    // -------------------------------------------------------
    bool         mPathGrid[GRID_COLS][GRID_ROWS];
    int          mDecorGrid[GRID_COLS][GRID_ROWS];  // 0=none 1=tree 2=rock 3=bush

    sf::Texture* mTexGrass;
    sf::Texture* mTexPathH;
    sf::Texture* mTexPathV;
    sf::Texture* mTexPathC_TL;   // └  road comes from left,  goes up
    sf::Texture* mTexPathC_TR;   // ┘  road comes from right, goes up
    sf::Texture* mTexPathC_BL;   // ┌  road comes from left,  goes down
    sf::Texture* mTexPathC_BR;   // ┐  road comes from right, goes down
    sf::Texture* mTexDecorTree;
    sf::Texture* mTexDecorRock;
    sf::Texture* mTexDecorBush;

    MapType mMapType;

    static const int MAX_WP = 512;
    int mPathCols[MAX_WP];
    int mPathRows[MAX_WP];
    int mWaypointCount;

    // -------------------------------------------------------
    // buildWaypointList
    // -------------------------------------------------------
    void buildWaypointList()
    {
        getPathCells(mPathCols, mPathRows, mWaypointCount, mMapType);
    }

    // -------------------------------------------------------
    // buildDecorGrid — scatter trees/rocks/bushes
    // Seeded by map type so layout is consistent per map.
    // -------------------------------------------------------
    void buildDecorGrid()
    {
        // Seed based on map type for stable layouts
        srand(static_cast<unsigned>(mMapType) * 137 + 42);

        for (int c = 0; c < GRID_COLS; ++c)
            for (int r = 0; r < GRID_ROWS; ++r)
                mDecorGrid[c][r] = 0;

        for (int c = 0; c < GRID_COLS; ++c)
        {
            for (int r = 0; r < GRID_ROWS; ++r)
            {
                if (mPathGrid[c][r]) continue;   // never on path

                int roll = rand() % 100;
                if      (roll < 7)  mDecorGrid[c][r] = 1;   // 7% tree
                else if (roll < 12) mDecorGrid[c][r] = 2;   // 5% rock
                else if (roll < 15) mDecorGrid[c][r] = 3;   // 3% bush
                // 85% empty grass
            }
        }
    }

    // -------------------------------------------------------
    // classifyPathTile — returns the correct texture pointer
    // for waypoint at (col,row) given its prev and next neighbours.
    // NO rotation, NO atan2. Pure integer direction math.
    // -------------------------------------------------------
    sf::Texture* classifyPathTile(int col, int row,
                                  int pCol, int pRow,
                                  int nCol, int nRow) const
    {
        // --- Straight tiles ---
        if (pCol == nCol) return mTexPathV;   // same column → vertical
        if (pRow == nRow) return mTexPathH;   // same row    → horizontal

        // --- Corner tile ---
        // entry direction (prev → this)
        int eDc = col - pCol;   // +1 = entered from left,  -1 = from right
        int eDr = row - pRow;   // +1 = entered from above, -1 = from below
        // exit direction (this → next)
        int xDc = nCol - col;   // +1 = going right, -1 = going left
        int xDr = nRow - row;   // +1 = going down,  -1 = going up

        // Map all 8 direction combos to 4 corner types:
        //   ┐ (BR): entering from left→going down  OR  entering from up→going left
        if ((eDc > 0 && xDr > 0) || (eDr < 0 && xDc < 0)) return mTexPathC_BR;
        //   ┘ (TR): entering from left→going up    OR  entering from down→going left
        if ((eDc > 0 && xDr < 0) || (eDr > 0 && xDc < 0)) return mTexPathC_TR;
        //   ┌ (BL): entering from right→going down OR  entering from up→going right
        if ((eDc < 0 && xDr > 0) || (eDr < 0 && xDc > 0)) return mTexPathC_BL;
        //   └ (TL): entering from right→going up   OR  entering from down→going right
        if ((eDc < 0 && xDr < 0) || (eDr > 0 && xDc > 0)) return mTexPathC_TL;

        return mTexPathH;   // fallback (should never reach)
    }

    // -------------------------------------------------------
    // drawTileA — System A tile draw (origin 0,0, top-left pos)
    // Scales texture to exactly CELL_SIZE × CELL_SIZE.
    // Draws a fallback coloured rect if tex is null.
    // -------------------------------------------------------
    void drawTileA(sf::RenderWindow& window, sf::Texture* tex,
                   float px, float py, sf::Color fallback) const
    {
        if (tex)
        {
            sf::Sprite spr(*tex);
            sf::Vector2u sz = tex->getSize();
            spr.setOrigin(0.f, 0.f);
            spr.setScale(
                (sz.x > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.x) : 1.f,
                (sz.y > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.y) : 1.f);
            spr.setPosition(px, py);
            window.draw(spr);
        }
        else
        {
            sf::RectangleShape rect(sf::Vector2f(
                static_cast<float>(CELL_SIZE), static_cast<float>(CELL_SIZE)));
            rect.setPosition(px, py);
            rect.setFillColor(fallback);
            window.draw(rect);
        }
    }

    // drawTileAShadow — same as drawTileA but darkened and offset (+4,+4)
    void drawTileAShadow(sf::RenderWindow& window, sf::Texture& tex,
                         float px, float py) const
    {
        sf::Sprite spr(tex);
        sf::Vector2u sz = tex.getSize();
        spr.setOrigin(0.f, 0.f);
        spr.setScale(
            (sz.x > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.x) : 1.f,
            (sz.y > 0) ? static_cast<float>(CELL_SIZE) / static_cast<float>(sz.y) : 1.f);
        spr.setPosition(px + 4.f, py + 4.f);
        spr.setColor(sf::Color(0, 0, 0, 110));
        window.draw(spr);
    }

    void drawMarker(sf::RenderWindow& window, int col, int row, sf::Color color) const
    {
        float cx = static_cast<float>(col * CELL_SIZE + CELL_SIZE / 2);
        float cy = static_cast<float>(MAP_OFFSET_Y + row * CELL_SIZE + CELL_SIZE / 2);
        sf::CircleShape dot(10.f);
        dot.setOrigin(10.f, 10.f);
        dot.setPosition(cx, cy);
        dot.setFillColor(color);
        dot.setOutlineColor(sf::Color::White);
        dot.setOutlineThickness(2.f);
        window.draw(dot);
    }
};
