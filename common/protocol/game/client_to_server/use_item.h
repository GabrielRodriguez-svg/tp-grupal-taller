#ifndef __USE_ITEM_H__
#define __USE_ITEM_H__

#include <cstdint>

#include "../game_operations.h"

namespace ClientOp {
struct UseItemDTO {
    ClientOp::GameOperations operation;
    ClientOp::SlotIDX slot;  // indice del slot del item en el inventario a usar
    uint16_t x_tile_position;
    uint16_t y_tile_position;

    UseItemDTO(const ClientOp::GameOperations& oper, const ClientOp::SlotIDX& slot,
               const uint16_t& x_tile_position, const uint16_t& y_tile_position):
            operation(oper),
            slot(slot),
            x_tile_position(x_tile_position),
            y_tile_position(y_tile_position) {}
};
}  // namespace ClientOp

#endif  // __USE_ITEM_H__
