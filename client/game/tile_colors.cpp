#include "game/tile_colors.h"

static constexpr SDL_Color UNKNOWN = {255, 0, 255, 255};

bool TileColors::is_painted(TileType type) {
    return type != TileType::EMPTY && type != TileType::EXIT_TRIGGER;
}

SDL_Color TileColors::of(TileType type) {
    switch (type) {
        case TileType::GRASS:
            return {96, 160, 72, 255};
        case TileType::WATER:
            return {64, 120, 200, 255};
        case TileType::SOIL:
            return {110, 74, 42, 255};
        case TileType::VPATH:
        case TileType::HPATH:
        case TileType::LPATH:
        case TileType::RPATH:
            return {194, 170, 120, 255};
        case TileType::COBBLE:
            return {140, 140, 140, 255};
        case TileType::FLOOR:
        case TileType::WOOD_FLOOR:
            return {160, 120, 80, 255};
        case TileType::RUG:
            return {170, 60, 70, 255};
        case TileType::TREE:
            return {34, 100, 40, 255};
        case TileType::FENCE:
            return {130, 90, 50, 255};
        case TileType::BRIDGE:
            return {150, 110, 70, 255};
        case TileType::HOUSE_ROOF:
            return {170, 60, 50, 255};
        case TileType::HOUSE_WALL:
            return {225, 205, 170, 255};
        case TileType::HOUSE_DOOR:
            return {90, 50, 30, 255};
        case TileType::WALL:
            return {70, 70, 80, 255};
        case TileType::INDOOR_WALL:
            return {95, 85, 80, 255};
        case TileType::STAIRS_UP:
            return {200, 200, 210, 255};
        case TileType::STAIRS_DOWN:
            return {50, 50, 60, 255};
        case TileType::STALL:
            return {200, 140, 60, 255};
        case TileType::FOUNTAIN:
            return {120, 170, 220, 255};
        case TileType::CAVE_ENTRANCE:
            return {40, 30, 30, 255};
        case TileType::BUNDLE_TABLE:
            return {190, 150, 80, 255};
        case TileType::FLOWERS:
            return {230, 120, 170, 255};
        case TileType::ROCK:
            return {120, 120, 125, 255};
        case TileType::STUMP:
            return {100, 70, 40, 255};
        case TileType::SIGN:
            return {180, 140, 90, 255};
        case TileType::LAMP:
            return {240, 220, 120, 255};
        case TileType::BED:
            return {200, 90, 100, 255};
        case TileType::EMPTY:
        case TileType::EXIT_TRIGGER:
        case TileType::COUNT:
            break;
    }
    return UNKNOWN;
}
