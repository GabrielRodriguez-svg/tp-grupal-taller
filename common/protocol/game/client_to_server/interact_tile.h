#ifndef __INTERACT_TILE_H__
#define __INTERACT_TILE_H__

#include <cstdint>

struct InteractTileDTO {
    uint16_t x_tile_position;
    uint16_t y_tile_position;

    InteractTileDTO(const uint16_t& x_tile_position, const uint16_t& y_tile_position):
            x_tile_position(x_tile_position), y_tile_position(y_tile_position) {}
};

#endif  // __INTERACT_TILE_H__
