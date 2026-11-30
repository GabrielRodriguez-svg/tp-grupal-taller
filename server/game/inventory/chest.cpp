#include "chest.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/inventory/item_info.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/inventory/item/item.h"


std::pair<std::unique_ptr<Item>, uint16_t> Chest::take_out_item(const uint8_t slot_idx,
                                                                const uint16_t amount) {
    return inventory.take_out_item(slot_idx, amount);
}

bool Chest::put_inside_item(std::unique_ptr<Item>&& item, const uint8_t slot_idx,
                            const uint16_t amount) {
    auto res = inventory.add_item_at_index(std::move(item), slot_idx, amount);

    if (res == InventoryResponse::OK) {
        return true;
    }
    return false;
}

bool Chest::put_inside_item(std::unique_ptr<Item>&& item, uint16_t amount) {
    return inventory.add_item(std::move(item), amount) == InventoryResponse::OK;
}

std::vector<SlotInfo> Chest::list_slots() const { return inventory.list_items(); }
