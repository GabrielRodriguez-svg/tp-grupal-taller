#ifndef __TILE_TYPE_H__
#define __TILE_TYPE_H__

#include <cstdint>

enum class TileType : uint8_t {
    EMPTY = 0,

    // ground
    GRASS,
    WATER,
    SOIL,
    VPATH,
    HPATH,
    LPATH,
    RPATH,
    COBBLE,
    FLOOR,
    WOOD_FLOOR,
    RUG,

    // structures
    TREE,
    FENCE,
    BRIDGE,
    HOUSE_ROOF,
    HOUSE_WALL,
    HOUSE_DOOR,
    WALL,
    INDOOR_WALL,
    STAIRS_UP,
    STAIRS_DOWN,
    STALL,
    FOUNTAIN,
    CAVE_ENTRANCE,
    BUNDLE_TABLE,
    EXIT_TRIGGER,

    // objects

    FLOWERS,
    ROCK,
    STUMP,
    SIGN,
    LAMP,
    BED,

    COUNT  // para recorrer el enum en tests
};

#endif  // __TILE_TYPE_H__
