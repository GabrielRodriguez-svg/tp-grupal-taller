#ifndef __TILE_FLAGS_H__
#define __TILE_FLAGS_H__

#include <cstdint>

enum class TileFlags : uint8_t {
    TILE_FLAG_NONE = 0,
    TILE_FLAG_TILLED = 1u << 0,
    TILE_FLAG_WATERED = 1u << 1,
    TILE_FLAG_NEEDS_WATER = 1u << 2,
    TILE_FLAG_READY_TO_HARVEST = 1u << 3
};

#endif  // __TILE_FLAGS_H__
