#ifndef __CHEST_CONTENT_H__
#define __CHEST_CONTENT_H__

#include <cstdint>
#include <utility>
#include <vector>

#include "common/protocol/inventory/item_info.h"

struct ChestContentDTO {
    uint16_t x_tile_position;
    uint16_t y_tile_position;
    std::vector<SlotInfo> items_in_chest;

    ChestContentDTO(const uint16_t& x_tile_position, const uint16_t& y_tile_position,
                    std::vector<SlotInfo>&& items_in_chest):
            x_tile_position(x_tile_position),
            y_tile_position(y_tile_position),
            items_in_chest(std::move(items_in_chest)) {}
};

#endif  // __CHEST_CONTENT_H__
