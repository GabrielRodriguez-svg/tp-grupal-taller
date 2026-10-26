#ifndef __TILE_TYPE_H__
#define __TILE_TYPE_H__

#include <cstdint>

enum class TileType : uint8_t {
    EMPTY,
    GRASS,
    WATER,
    FARMLAND,
    DOOR,
    BED,
    WINDOW,
};

#endif  // __TILE_TYPE_H__
