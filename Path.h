#pragma once
#include <SFML/Graphics.hpp>
#include "Constants.h"

// -------------------------------------------------------
// Path generators for three map types.
// All paths live on the 20x15 grid and start at col=0
// and exit at col=19. MAP_OFFSET_Y is handled in render.
// -------------------------------------------------------

// -------
// Map 0: S-Shape (original)
// -------
inline void getPathCells_SShape(int outCols[], int outRows[], int& outCount)
{
    int idx = 0;
    // Seg1: row=2, col=0..17
    for (int c = 0; c <= 17; ++c) { outCols[idx]=c;  outRows[idx]=2;  ++idx; }
    // Seg2: col=17, row=3..7
    for (int r = 3; r <= 7;  ++r) { outCols[idx]=17; outRows[idx]=r;  ++idx; }
    // Seg3: row=7, col=16..2
    for (int c = 16; c >= 2; --c) { outCols[idx]=c;  outRows[idx]=7;  ++idx; }
    // Seg4: col=2, row=8..12
    for (int r = 8; r <= 12; ++r) { outCols[idx]=2;  outRows[idx]=r;  ++idx; }
    // Seg5: row=12, col=3..19
    for (int c = 3; c <= 19; ++c) { outCols[idx]=c;  outRows[idx]=12; ++idx; }
    outCount = idx;
}

// -------
// Map 1: ZigZag — sharp vertical teeth across the grid
// Entry col=0 row=1, exit col=19 row=13
// -------
inline void getPathCells_ZigZag(int outCols[], int outRows[], int& outCount)
{
    int idx = 0;

    // Helper lambdas replaced by loops for no-STL rule
    // Horizontal run
    auto hrun = [&](int r, int c0, int c1)
    {
        if (c0 <= c1) for (int c=c0; c<=c1; ++c) { outCols[idx]=c; outRows[idx]=r; ++idx; }
        else          for (int c=c0; c>=c1; --c) { outCols[idx]=c; outRows[idx]=r; ++idx; }
    };
    auto vrun = [&](int c, int r0, int r1)
    {
        if (r0 <= r1) for (int r=r0; r<=r1; ++r) { outCols[idx]=c; outRows[idx]=r; ++idx; }
        else          for (int r=r0; r>=r1; --r) { outCols[idx]=c; outRows[idx]=r; ++idx; }
    };

    // Tooth 1
    hrun(1,  0,  3);
    vrun(3,  1, 13);
    hrun(13, 3,  7);
    vrun(7, 13,  1);
    // Tooth 2
    hrun(1,  7, 11);
    vrun(11, 1, 13);
    hrun(13,11, 15);
    vrun(15,13,  1);
    // Tooth 3 → exit
    hrun(1, 15, 19);
    vrun(19, 1, 13);
    hrun(13,19, 19);   // single col, effectively already at exit

    outCount = idx;
}

// -------
// Map 2: Spiral — winds inward then back out to exit
// Entry col=0, row=7 (mid-left); exit col=19, row=7 (mid-right)
// -------
inline void getPathCells_Spiral(int outCols[], int outRows[], int& outCount)
{
    int idx = 0;

    auto hrun = [&](int r, int c0, int c1)
    {
        if (c0 <= c1) for (int c=c0; c<=c1; ++c) { outCols[idx]=c; outRows[idx]=r; ++idx; }
        else          for (int c=c0; c>=c1; --c) { outCols[idx]=c; outRows[idx]=r; ++idx; }
    };
    auto vrun = [&](int c, int r0, int r1)
    {
        if (r0 <= r1) for (int r=r0; r<=r1; ++r) { outCols[idx]=c; outRows[idx]=r; ++idx; }
        else          for (int r=r0; r>=r1; --r) { outCols[idx]=c; outRows[idx]=r; ++idx; }
    };

    // Enter from left at row 0, go right
    hrun(0, 0, 19);
    // Down right side
    vrun(19, 1, 14);
    // Left along bottom
    hrun(14, 18, 1);
    // Up left side (inner)
    vrun(1, 13, 2);
    // Right along top inner
    hrun(2, 2, 17);
    // Down inner right
    vrun(17, 3, 12);
    // Left inner bottom
    hrun(12, 16, 3);
    // Up inner
    vrun(3, 11, 4);
    // Right mid
    hrun(4, 4, 15);
    // Down to center
    vrun(15, 5, 10);
    // Left to center col
    hrun(10, 14, 5);
    // Up a bit then exit right
    vrun(5, 9, 7);
    hrun(7, 6, 19);

    outCount = idx;
}

// -------------------------------------------------------
// Unified dispatcher — call with a MapType
// -------------------------------------------------------
inline void getPathCells(int outCols[], int outRows[], int& outCount,
                          MapType mapType = MapType::SShape)
{
    switch (mapType)
    {
    case MapType::ZigZag: getPathCells_ZigZag(outCols, outRows, outCount); break;
    case MapType::Spiral: getPathCells_Spiral(outCols, outRows, outCount); break;
    default:              getPathCells_SShape(outCols, outRows, outCount); break;
    }
}

// Build occupancy grid for a given map type
inline bool buildPathGrid(bool grid[GRID_COLS][GRID_ROWS],
                           MapType mapType = MapType::SShape)
{
    for (int c = 0; c < GRID_COLS; ++c)
        for (int r = 0; r < GRID_ROWS; ++r)
            grid[c][r] = false;

    const int MAX_PATH = 512;
    int pCols[MAX_PATH], pRows[MAX_PATH];
    int count = 0;
    getPathCells(pCols, pRows, count, mapType);

    for (int i = 0; i < count; ++i)
    {
        int c = pCols[i], r = pRows[i];
        if (c >= 0 && c < GRID_COLS && r >= 0 && r < GRID_ROWS)
            grid[c][r] = true;
    }
    return true;
}

// World-space pixel center of a grid cell (accounts for top HUD bar)
inline sf::Vector2f cellCenter(int col, int row)
{
    return sf::Vector2f(
        static_cast<float>(col * CELL_SIZE + CELL_SIZE / 2),
        static_cast<float>(MAP_OFFSET_Y + row * CELL_SIZE + CELL_SIZE / 2));
}
