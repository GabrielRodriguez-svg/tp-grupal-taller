#ifndef __CHEST_H__
#define __CHEST_H__

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/inventory/item_info.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/item/item.h"

static constexpr uint8_t CHEST_SIZE = 30;

class Chest {
private:
    Inventory inventory;

public:
    Chest(): inventory(CHEST_SIZE) {}

    // saca el item del cofre
    std::pair<std::unique_ptr<Item>, uint16_t> take_out_item(const uint8_t slot_idx,
                                                             const uint16_t amount);

    // indica si pudo ubicar el ítem en el slot con la cantidad recibida.
    // si ya estaba ocupada, retorna false, de caso contrario true
    bool put_inside_item(std::unique_ptr<Item>&& item, const uint8_t slot_idx,
                         const uint16_t amount);
    bool put_inside_item(std::unique_ptr<Item>&& item, uint16_t amount);

    std::vector<SlotInfo> list_slots() const;
};

#endif  // __CHEST_H__
