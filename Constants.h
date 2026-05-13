#pragma once

// -------------------------------------------------------
// Window — full 1920x1080
// -------------------------------------------------------
const int WINDOW_WIDTH  = 1920;
const int WINDOW_HEIGHT = 1080;

// -------------------------------------------------------
// Grid — 20x15 cells
// Each cell is now 64px so the map fills 1280x960.
// The sidebar takes the remaining 640px on the right.
// -------------------------------------------------------
// -------------------------------------------------------
// Grid — 16x11 cells at 112px each
// Map fills 1792 x (60+1232) = fits inside 1920x1080 when
// MAP_OFFSET_Y is accounted for.  Fewer, larger cells means
// everything on screen is visibly bigger / zoomed in.
// Path.h generates paths on a 20x15 logical grid but we
// render using CELL_SIZE so bigger cell = bigger everything.
// -------------------------------------------------------
const int GRID_COLS = 20;
const int GRID_ROWS = 15;

// CELL_SIZE drives the zoom.
// Available height for map = WINDOW_HEIGHT - HUD_HEIGHT = 1080-60 = 1020
// Available width for map  = WINDOW_WIDTH  - SIDEBAR_WIDTH
// We want exactly 15 rows and 20 cols to fit, so:
//   CELL_SIZE = floor(min(1020/15, 1600/20)) = floor(min(68,80)) = 68
// Round up to 72 for a visually satisfying zoom:
const int CELL_SIZE = 72;

// Map area
const int MAP_WIDTH  = GRID_COLS * CELL_SIZE;   // 20*72 = 1440
const int MAP_HEIGHT = GRID_ROWS * CELL_SIZE;   // 15*72 = 1080

// Top HUD bar
const int HUD_HEIGHT   = 60;
const int MAP_OFFSET_Y = HUD_HEIGHT;            // map starts at y=60

// Sidebar — everything to the right of the map
const int SIDEBAR_X     = MAP_WIDTH;            // 1440
const int SIDEBAR_WIDTH = WINDOW_WIDTH - MAP_WIDTH; // 480

// -------------------------------------------------------
// Economy
// -------------------------------------------------------
const int STARTING_GOLD  = 200;
const int STARTING_LIVES = 10;

// -------------------------------------------------------
// Tower costs
// -------------------------------------------------------
const int COST_CANNON     = 50;
const int COST_SNIPER     = 75;
const int COST_MACHINEGUN = 60;
const int COST_SLOW       = 65;
const int COST_POISON     = 80;

// -------------------------------------------------------
// Gold per kill
// -------------------------------------------------------
const int GOLD_BASIC  = 10;
const int GOLD_FAST   = 8;
const int GOLD_TANK   = 25;
const int GOLD_FLYING = 15;
const int GOLD_REGEN  = 20;

// -------------------------------------------------------
// Waves
// -------------------------------------------------------
const int TOTAL_WAVES = 5;

// -------------------------------------------------------
// Map types
// -------------------------------------------------------
enum class MapType { SShape = 0, ZigZag = 1, Spiral = 2 };
