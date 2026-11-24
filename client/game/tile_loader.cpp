#include "game/tile_loader.h"

#include <string>

namespace {
constexpr int GRASS_PLAIN_COPIES = 40;
constexpr int SOIL_PLAIN_COPIES = 10;
constexpr int ROUND_TREE_COPIES = 4;
constexpr int PINE_COPIES = 2;
constexpr int SINGLE = 1;

constexpr int WATER_FIRST = 0;
constexpr int WATER_LAST = 5;
constexpr int WATER_CENTER = 2;
constexpr int WATER_MIDDLE_CELLS = 4;

// constantes de la mezcla de bits que convierte (col, row) en un numero repartido
constexpr unsigned HASH_COL_PRIME = 73856093U;
constexpr unsigned HASH_ROW_PRIME = 19349663U;
constexpr unsigned HASH_MULTIPLIER = 0x5bd1e995U;
constexpr unsigned HASH_SHIFT = 15U;
}  // namespace

TileLoader::TileLoader(SDL2pp::Renderer& renderer): sheets(), variants(build_variants()) {
    const size_t count = static_cast<size_t>(Sheet::COUNT);
    sheets.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        sheets.emplace_back(renderer, std::string(ASSETS_DIR) + TILES_SUBDIR + SHEET_FILES[i]);
    }
}

bool TileLoader::draw(SDL2pp::Renderer& renderer, TileType type, int col, int row, unsigned edges,
                      int x, int y, int tile_size) {
    Cell cell{Sheet::GROUND, 0, 0, 1, 1};
    if (type == TileType::WATER) {
        cell = water_cell(col, row, edges);
    } else {
        const auto found = variants.find(type);
        if (found == variants.end()) {
            return false;
        }
        const std::vector<Cell>& options = found->second;
        cell = options[mix(col, row) % options.size()];
    }

    const SDL2pp::Rect source(cell.col * CELL_SIZE, cell.row * CELL_SIZE,
                              cell.cells_wide * CELL_SIZE, cell.cells_high * CELL_SIZE);

    const int dest_w = cell.cells_wide * tile_size;
    const int dest_h = cell.cells_high * tile_size;
    const SDL2pp::Rect dest(x - (dest_w - tile_size) / 2, y - (dest_h - tile_size), dest_w, dest_h);

    renderer.Copy(sheets[static_cast<size_t>(cell.sheet)], source, dest);
    return true;
}

// private methods

void TileLoader::add(std::vector<Cell>& list, const Cell& cell, int copies) {
    for (int i = 0; i < copies; ++i) {
        list.push_back(cell);
    }
}

unsigned TileLoader::mix(int col, int row) {
    unsigned hash = static_cast<unsigned>(col) * HASH_COL_PRIME ^
                    static_cast<unsigned>(row) * HASH_ROW_PRIME;
    hash ^= hash >> HASH_SHIFT;
    hash *= HASH_MULTIPLIER;
    hash ^= hash >> HASH_SHIFT;
    return hash;
}

std::unordered_map<TileType, std::vector<TileLoader::Cell>> TileLoader::build_variants() {
    std::unordered_map<TileType, std::vector<Cell>> table;

    std::vector<Cell>& grass = table[TileType::GRASS];
    add(grass, {Sheet::GROUND, 0, 0, 1, 1}, GRASS_PLAIN_COPIES);
    for (int col = 1; col <= 9; ++col) {
        add(grass, {Sheet::GROUND, 0, col, 1, 1}, SINGLE);
    }

    std::vector<Cell>& soil = table[TileType::SOIL];
    add(soil, {Sheet::GROUND, 2, 0, 1, 1}, SOIL_PLAIN_COPIES);
    for (int col = 1; col <= 4; ++col) {
        add(soil, {Sheet::GROUND, 2, col, 1, 1}, SINGLE);
    }

    std::vector<Cell>& trees = table[TileType::TREE];
    add(trees, {Sheet::TREES, 0, 0, 2, 2}, ROUND_TREE_COPIES);
    add(trees, {Sheet::TREES, 0, 4, 2, 2}, ROUND_TREE_COPIES);
    add(trees, {Sheet::TREES, 0, 2, 2, 2}, SINGLE);
    add(trees, {Sheet::TREES, 0, 6, 2, 2}, SINGLE);
    add(trees, {Sheet::TREES, 0, 8, 2, 2}, SINGLE);
    for (int col = 0; col <= 6; col += 2) {
        add(trees, {Sheet::TREES, 2, col, 2, 2}, PINE_COPIES);
    }

    std::vector<Cell>& rocks = table[TileType::ROCK];
    for (int row = 0; row <= 3; ++row) {
        for (int col = 0; col <= 2; ++col) {
            add(rocks, {Sheet::STONES, row, col, 1, 1}, SINGLE);
        }
    }

    std::vector<Cell>& flowers = table[TileType::FLOWERS];
    for (int row = 0; row <= 2; ++row) {
        for (int col = 4; col <= 6; ++col) {
            add(flowers, {Sheet::DECORATIONS, row, col, 1, 1}, SINGLE);
        }
    }

    std::vector<Cell>& stumps = table[TileType::STUMP];
    for (int col = 0; col <= 2; ++col) {
        add(stumps, {Sheet::DECORATIONS, 4, col, 1, 1}, SINGLE);
    }

    add(table[TileType::WATER], {Sheet::WATER, 2, 2, 1, 1}, SINGLE);
    add(table[TileType::HPATH], {Sheet::PATH, 3, 1, 1, 1}, SINGLE);
    add(table[TileType::VPATH], {Sheet::PATH, 1, 3, 1, 1}, SINGLE);
    add(table[TileType::LPATH], {Sheet::PATH, 1, 1, 1, 1}, SINGLE);
    add(table[TileType::RPATH], {Sheet::PATH, 1, 1, 1, 1}, SINGLE);
    add(table[TileType::FENCE], {Sheet::FENCES, 0, 1, 1, 1}, SINGLE);

    return table;
}

TileLoader::Cell TileLoader::water_cell(int col, int row, unsigned edges) {
    const bool top = (edges & EDGE_TOP) != 0;
    const bool bottom = (edges & EDGE_BOTTOM) != 0;
    const bool left = (edges & EDGE_LEFT) != 0;
    const bool right = (edges & EDGE_RIGHT) != 0;

    int cell_row = top ? WATER_FIRST : (bottom ? WATER_LAST : WATER_CENTER);
    int cell_col = left ? WATER_FIRST : (right ? WATER_LAST : WATER_CENTER);

    if ((top || bottom) && !left && !right) {
        cell_col = 1 + col % WATER_MIDDLE_CELLS;
    }
    if ((left || right) && !top && !bottom) {
        cell_row = 1 + row % WATER_MIDDLE_CELLS;
    }
    return {Sheet::WATER, cell_row, cell_col, 1, 1};
}
