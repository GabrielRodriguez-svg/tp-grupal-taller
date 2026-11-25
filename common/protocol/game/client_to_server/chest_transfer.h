#ifndef __CHEST_TRANSFER_H__
#define __CHEST_TRANSFER_H__

#include <cstdint>

#include "../game_operations.h"


struct ChestTransferDTO {
    uint16_t x_tile_position;
    uint16_t y_tile_position;

    // true si es del cofre al inventario, false si es del inventario al cofre
    bool is_from_chest;
    ClientOp::SlotIDX slot;
    uint8_t amount;

    ChestTransferDTO(const uint16_t& x_tile_position, const uint16_t& y_tile_position,
                     const bool& is_from_chest, ClientOp::SlotIDX slot, uint8_t amount):
            x_tile_position(x_tile_position),
            y_tile_position(y_tile_position),
            is_from_chest(is_from_chest),
            slot(slot),
            amount(amount) {}
};

#endif  // __CHEST_TRANSFER_H__
