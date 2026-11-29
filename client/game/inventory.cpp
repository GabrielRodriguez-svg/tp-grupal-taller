#include "game/inventory.h"

#include <cstddef>

Inventory::Inventory(): all_slots(), selected(0) {}

void Inventory::update(const InventoryDTO& inventory) { all_slots = inventory.all_inventory; }

void Inventory::select(int slot) {
    if (slot < 0 || slot >= HOTBAR_SLOTS) {
        return;
    }
    selected = slot;
}

int Inventory::selected_slot() const { return selected; }

SlotInfo Inventory::slot(int index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= all_slots.size()) {
        return SlotInfo{};
    }
    return all_slots[static_cast<std::size_t>(index)];
}

int Inventory::slot_count() const { return static_cast<int>(all_slots.size()); }
