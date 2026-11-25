#ifndef __INVENTORY_DTO_H__
#define __INVENTORY_DTO_H__

#include <utility>
#include <vector>

#include "common/protocol/inventory/item_info.h"

struct InventoryDTO {
    std::vector<SlotInfo> all_inventory;

    explicit InventoryDTO(std::vector<SlotInfo>&& all_inventory):
            all_inventory(std::move(all_inventory)) {}
};

#endif  // __INVENTORY_DTO_H__
