#ifndef __CHEST_TRANSFER_H__
#define __CHEST_TRANSFER_H__

#include <cstdint>

#include "../game_operations.h"


namespace ClientOp {
struct ChestTransferDTO {
    ClientOp::GameOperations operation;
    uint16_t x_tile_position;
    uint16_t y_tile_position;
    // 0 si es del inventario al cofre; 1 si es del cofre al inventario
    ClientOp::DirectionFlag direction;
    ClientOp::SlotIDX slot;
    uint8_t amount;

    ChestTransferDTO(const ClientOp::GameOperations& oper, const uint16_t& x_tile_position,
                     const uint16_t& y_tile_position, const ClientOp::DirectionFlag dir,
                     ClientOp::SlotIDX slot, uint8_t amount):
            operation(oper),
            x_tile_position(x_tile_position),
            y_tile_position(y_tile_position),
            direction(dir),
            slot(slot),
            amount(amount) {}
};
}  // namespace ClientOp

#endif  // __CHEST_TRANSFER_H__
