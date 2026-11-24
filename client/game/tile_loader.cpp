#include "game/tile_loader.h"

#include <string>

TileLoader::TileLoader(SDL2pp::Renderer& renderer) {
    const size_t count = static_cast<size_t>(Sheet::COUNT);
    sheets.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        sheets.emplace_back(renderer, std::string(ASSETS_DIR) + TILES_SUBDIR + SHEET_FILES[i]);
    }
}

bool TileLoader::draw(SDL2pp::Renderer& renderer, TileType type, int x, int y, int tile_size) {
    const std::optional<Cell> cell = cell_of(type);
    if (!cell) {
        return false;
    }

    const SDL2pp::Rect source(cell->col * CELL_SIZE, cell->row * CELL_SIZE,
                              cell->cells_wide * CELL_SIZE, cell->cells_high * CELL_SIZE);

    const int dest_w = cell->cells_wide * tile_size;
    const int dest_h = cell->cells_high * tile_size;
    const SDL2pp::Rect dest(x - (dest_w - tile_size) / 2, y - (dest_h - tile_size), dest_w, dest_h);

    renderer.Copy(sheets[static_cast<size_t>(cell->sheet)], source, dest);
    return true;
}

// private methods

std::optional<TileLoader::Cell> TileLoader::cell_of(TileType type) {
    switch (type) {
        case TileType::GRASS:
            return Cell{Sheet::GROUND, 0, 0, 1, 1};
        case TileType::SOIL:
            return Cell{Sheet::GROUND, 2, 0, 1, 1};
        case TileType::WATER:
            return Cell{Sheet::WATER, 2, 2, 1, 1};
        case TileType::HPATH:
            return Cell{Sheet::PATH, 3, 1, 1, 1};
        case TileType::VPATH:
            return Cell{Sheet::PATH, 1, 3, 1, 1};
        case TileType::LPATH:
        case TileType::RPATH:
            return Cell{Sheet::PATH, 1, 1, 1, 1};
        case TileType::FENCE:
            return Cell{Sheet::FENCES, 0, 1, 1, 1};
        case TileType::ROCK:
            return Cell{Sheet::STONES, 0, 0, 1, 1};
        case TileType::STUMP:
            return Cell{Sheet::DECORATIONS, 4, 0, 1, 1};
        case TileType::FLOWERS:
            return Cell{Sheet::DECORATIONS, 2, 4, 1, 1};
        case TileType::TREE:
            return Cell{Sheet::TREES, 0, 0, 2, 2};
        default:
            return std::nullopt;
    }
}
