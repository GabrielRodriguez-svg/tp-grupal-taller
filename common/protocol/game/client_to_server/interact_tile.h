#ifndef __INTERACT_TILE_H__
#define __INTERACT_TILE_H__

#include <cstdint>

#include "../game_operations.h"

namespace ClientOp {
struct InteractTileDTO {
    ClientOp::GameOperations operation;
    uint16_t x_tile_position;
    uint16_t y_tile_position;

    InteractTileDTO(const ClientOp::GameOperations& oper, const uint16_t& x_tile_position,
                    const uint16_t& y_tile_position):
            operation(oper), x_tile_position(x_tile_position), y_tile_position(y_tile_position) {}
};
}  // namespace ClientOp
#endif  // __INTERACT_TILE_H__
