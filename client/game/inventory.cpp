#include "game/inventory.h"

#include <cstddef>

#include "common/protocol/inventory/tool_type.h"

Inventory::Inventory(): all_slots(), selected(0) {}

void Inventory::update(const InventoryDTO& inventory) {
    all_slots.clear();
    all_slots.reserve(inventory.all_inventory.size());
    for (const SlotInfo& slot: inventory.all_inventory) {
        all_slots.push_back(to_slot(slot));
    }
}

void Inventory::select(int slot) {
    if (slot < 0 || slot >= HOTBAR_SLOTS) {
        return;
    }
    selected = slot;
}

int Inventory::selected_slot() const { return selected; }

Inventory::Slot Inventory::slot(int index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= all_slots.size()) {
        return Slot{};
    }
    return all_slots[static_cast<std::size_t>(index)];
}

// private methods

Inventory::Slot Inventory::to_slot(const SlotInfo& slot) {
    if (slot.info.item_type != static_cast<uint8_t>(ItemType::TOOL)) {
        return Slot{};
    }

    switch (static_cast<ToolType>(slot.info.subtype)) {
        case ToolType::PICKAXE:
            return Slot{Icon::PICKAXE, slot.amount};
        case ToolType::SHOVEL:
            return Slot{Icon::SHOVEL, slot.amount};
        case ToolType::SWORD:
            return Slot{Icon::SWORD, slot.amount};
        case ToolType::WATERING_CAN:
            return Slot{Icon::WATERING_CAN, slot.amount};
    }
    return Slot{};
}
