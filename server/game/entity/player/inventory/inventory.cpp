#include "inventory.h"


Inventory::Inventory(uint32_t inventory_size): inventory_size(inventory_size), items{} {}

bool Inventory::is_full() const { return items.size() >= inventory_size; }

std::vector<ItemInfoWithAmount> Inventory::list_items() const {
    std::vector<ItemInfoWithAmount> items_list{};

    for (const auto& ptr: items) {
        if (ptr->item.has_value()) {
            auto&& item_info = ptr->item->get_info();
            items_list.emplace_back(std::move(item_info));
        } else {
            items_list.emplace_back(
                    ItemInfoWithAmount{.info = {.item_type = 0, .subtype = 0}, .amount = 0});
        }
    }
    return items_list;
}
