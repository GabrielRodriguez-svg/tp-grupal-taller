#include "game/farmland_cells.h"

static constexpr int TILE = 16;
static constexpr int BLOCK_WIDTH = 64;
static constexpr int DRY_BLOCK = 0;
static constexpr int WET_BLOCK = 1;

static constexpr int BOTH_SIDES = 1;
static constexpr int ONLY_AFTER = 0;
static constexpr int ONLY_BEFORE = 2;
static constexpr int NO_NEIGHBORS = 3;

SDL2pp::Rect FarmlandCells::cell_of(bool watered, const Neighbors& neighbors) {
    const int block = watered ? WET_BLOCK : DRY_BLOCK;
    const int column = index_on_axis(neighbors.west, neighbors.east);
    const int row = index_on_axis(neighbors.north, neighbors.south);
    return SDL2pp::Rect(block * BLOCK_WIDTH + column * TILE, row * TILE, TILE, TILE);
}

// private methods

int FarmlandCells::index_on_axis(bool before, bool after) {
    if (before && after) {
        return BOTH_SIDES;
    }
    if (after) {
        return ONLY_AFTER;
    }
    if (before) {
        return ONLY_BEFORE;
    }
    return NO_NEIGHBORS;
}
