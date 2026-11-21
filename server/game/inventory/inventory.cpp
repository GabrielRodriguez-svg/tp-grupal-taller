#include "inventory.h"

Inventory::Inventory(uint32_t inventory_size): slots(inventory_size) {}


uint32_t Inventory::empty_slots() const {
    return std::count_if(slots.begin(), slots.end(),
                         [](const Slot& slot) { return slot.item == nullptr; });
}

std::optional<uint8_t> Inventory::find_empty_slot() const {
    uint8_t counter = 0;
    for (const auto& slot: slots) {
        if (slot.item == nullptr) {
            return counter;
        }
        counter += 1;
    }
    return std::nullopt;
}

std::optional<uint8_t> Inventory::find_index_for_item(const std::unique_ptr<Item>& item) const {

    // prime buscamos un candidato que sea el mismo item y tenga espacio
    uint8_t counter = 0;
    for (const auto& slot: slots) {
        if (slot.item != nullptr && slot.item->get_type() != ItemType::TOOL &&
            slot.amount < MAX_STACKED) {

            if (are_equals(slot.item, item)) {
                return counter;
            }
        }
        counter += 1;
    }

    auto empty_slot = find_empty_slot();
    if (empty_slot.has_value()) {
        return empty_slot.value();
    }

    return std::nullopt;
}

bool Inventory::tool_repeated(const std::unique_ptr<Item>& item) const {
    return std::any_of(slots.begin(), slots.end(), [&item, this](const Slot& slot) {
        // filtramos por herramienta y slot ocupado
        // no es necesario filtrar por calidad ya que cada herramienta tiene la misma calidad
        if (slot.item != nullptr && slot.item->get_type() == ItemType::TOOL) {
            return are_equals(slot.item, item);
        }
        return false;
    });
}

bool Inventory::are_equals(const std::unique_ptr<Item>& item_a,
                           const std::unique_ptr<Item>& item_b) const {
    return *item_a == *item_b;
}


InventoryResponse Inventory::add_if_item_is_tool(std::unique_ptr<Item>&& item) {
    // si está repetida no se agrega
    if (tool_repeated(item)) {
        return InventoryResponse::REPEATED_TOOL;
    }

    // si se pudo insertar en un slot vacío, todo OK de lo contrario es porque estaba lleno
    if (put_item_into_empty_slot(std::move(item), TOOL_AMOUNT)) {
        return InventoryResponse::OK;
    }
    return InventoryResponse::FULL_INVENTORY;
}

InventoryResponse Inventory::add_if_item_is_not_tool(std::unique_ptr<Item>&& item,
                                                     uint32_t amount_to_add) {
    auto idx = find_index_for_item(item);
    // no encontró un slot donde entre sea del mismo item o vacío
    if (!idx.has_value()) {
        return InventoryResponse::FULL_INVENTORY;
    }

    auto& slot = slots[idx.value()];
    // entra, por lo tanto no hace falta mas que guardar en el mismo slot
    // eso incluye si era vacío o era del mismo item
    if (slot.amount + amount_to_add <= MAX_STACKED) {
        if (slot.item == nullptr) {
            slot.item = std::move(item);
        }
        slot.amount += amount_to_add;
        return InventoryResponse::OK;
    }

    // llegados acá, necesitamos mas de 1 slot
    // restamos lo que es guardar algo de la cantidad en el slot encontrado
    // si está vacio de igual manera funciona ya que el amount = 0 para todo slot vacío
    auto real_amount_to_stack = amount_to_add - (MAX_STACKED - slot.amount);
    auto needed_empty_slots = (real_amount_to_stack + MAX_STACKED - 1) / MAX_STACKED;

    // si el encontrado era vacio, necesitamos contar 1 vacio más
    needed_empty_slots = (slot.item == nullptr) ? needed_empty_slots + 1 : needed_empty_slots;

    auto empty_slots_ = empty_slots();
    if (empty_slots_ < needed_empty_slots) {
        return InventoryResponse::FULL_INVENTORY;
    }

    if (slot.item == nullptr) {
        slot.item = item->clone();
    }
    slot.amount = MAX_STACKED;

    // entra, entonces lo llenamos
    while (real_amount_to_stack > NO_AMOUNT) {
        if (real_amount_to_stack > MAX_STACKED) {
            put_item_into_empty_slot(std::move(item->clone()), MAX_STACKED);
            real_amount_to_stack -= MAX_STACKED;
        } else {
            put_item_into_empty_slot(std::move(item), real_amount_to_stack);
            real_amount_to_stack = NO_AMOUNT;
        }
    }
    return InventoryResponse::OK;
}

bool Inventory::put_item_into_empty_slot(std::unique_ptr<Item>&& item, uint32_t amount_to_add) {
    auto idx = find_empty_slot();
    if (idx.has_value()) {
        // se encontró uno vacío
        slots[idx.value()].item = std::move(item);
        slots[idx.value()].amount = amount_to_add;
        return true;
    }
    return false;
}

InventoryResponse Inventory::add_item(std::unique_ptr<Item>&& item,
                                      const uint32_t amount_to_stack) {
    // valida si el item y la cantidad son válidas
    auto res = is_valid(item, amount_to_stack);
    if (res != InventoryResponse::OK) {
        return res;
    }

    if (item->get_type() == ItemType::TOOL) {
        return add_if_item_is_tool(std::move(item));
    }
    return add_if_item_is_not_tool(std::move(item), amount_to_stack);
}

InventoryResponse Inventory::is_valid(const std::unique_ptr<Item>& item,
                                      const uint32_t amount_to_stack) const {
    if (amount_to_stack == NO_AMOUNT) {
        return InventoryResponse::INVALID_AMOUNT;
    } else if (item == nullptr) {
        return InventoryResponse::INVALID_ITEM;
    }
    return InventoryResponse::OK;
}

InventoryResponse Inventory::add_item_at_index(std::unique_ptr<Item>&& item, const uint8_t index,
                                               const uint32_t amount_to_stack) {

    if (index >= slots.size()) {
        return InventoryResponse::INVALID_SLOT;
    }
    auto res = is_valid(item, amount_to_stack);
    if (res != InventoryResponse::OK) {
        return res;
    }

    if (item->get_type() == ItemType::TOOL) {
        if (tool_repeated(item)) {
            return InventoryResponse::REPEATED_TOOL;
        } else if (amount_to_stack != ONE_UNIT) {
            return InventoryResponse::INVALID_AMOUNT;
        }
    }

    auto& slot = slots[index];

    if (slot.item != nullptr && !are_equals(slot.item, item)) {
        return InventoryResponse::SLOT_OCUPPIED;
    }

    if (slot.amount + amount_to_stack > MAX_STACKED) {
        return InventoryResponse::FULL_SLOT;
    }

    slot.amount += amount_to_stack;
    if (slot.item == nullptr) {
        slot.item = std::move(item);
    }

    return InventoryResponse::OK;
}

bool Inventory::use_item(const uint8_t slot_idx, Context& context) {
    // indice mayor al de los disponibles del inventario
    if (slot_idx >= slots.size()) {
        return false;
    }

    auto& slot_ = slots[slot_idx];
    if (slot_.item == nullptr) {
        return false;
    }

    auto used = slot_.item->use(context);

    if (slot_.item->get_type() != ItemType::TOOL && used) {
        reduce_amount_of_item(slot_idx, ONE_UNIT);
    }

    return used;
}

InventoryResponse Inventory::reduce_amount_of_item(uint8_t inventory_idx,
                                                   uint32_t amount_to_reduce) {

    if (inventory_idx >= slots.size()) {
        return InventoryResponse::INVALID_SLOT;
    }

    auto& slot = slots[inventory_idx];

    // no hay item para reducir
    if (slot.item == nullptr) {
        return InventoryResponse::INVALID_SLOT;
    } else if (slot.item->get_type() == ItemType::TOOL) {
        return InventoryResponse::TOOL_CANNOT_BE_DROPPED;
    } else if (slot.amount == NO_AMOUNT || slot.amount < amount_to_reduce) {
        return InventoryResponse::INSUFFICIENT_AMOUNT;
    }

    slot.amount -= amount_to_reduce;

    if (slot.amount == NO_AMOUNT) {
        slot.item.reset();
    }

    return InventoryResponse::OK;
}

std::vector<SlotInfo> Inventory::list_items() const {
    std::vector<SlotInfo> items_list{};

    for (const auto& slot: slots) {
        if (slot.item != nullptr) {
            items_list.emplace_back(SlotInfo{.info = slot.item->get_info(), .amount = slot.amount});
        } else {
            // empty slot, el type = 0 del item significa NONE = EMPTY = No hay
            items_list.emplace_back(
                    SlotInfo{.info = ItemInfo{.item_type = static_cast<uint8_t>(ItemType::NONE),
                                              .subtype = static_cast<uint8_t>(ItemType::NONE),
                                              .quality = static_cast<uint8_t>(Quality::Base)},
                             .amount = NO_AMOUNT});
        }
    }

    return items_list;
}
