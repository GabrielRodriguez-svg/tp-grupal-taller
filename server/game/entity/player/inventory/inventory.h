#ifndef __INVENTORY_H__
#define __INVENTORY_H__

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include "../../../item/item.h"

#include "inventory_status.h"

struct Slot {
    std::optional<Item> item;
    uint8_t amount = 0;
};

class Inventory {
private:
    const uint8_t inventory_size;
    std::vector<std::unique_ptr<Slot>> items;


public:
    explicit Inventory(uint32_t inventory_size);

    bool is_full() const;

    // Recibe o no por parámetro el item por indice;
    // si no lo recibe por indice, se appendea
    InventoryResponse add_item(Item&& item);


    // usa el item correspondiente del indice;
    // si no hay ningun item no hace nada; si hay uno realiza lo que corresponda y se resta
    // su cantidad si es necesario
    void use_item(const uint8_t inventory_idx);

    // Reduce la cantidad del item; si es tool siempre va a ser 1, pero nunca se borran
    // si es cualquier otro objeto apilable le reduce la cantidad. Si era 1 anteriormente
    // también se lo elimina del inventario
    InventoryResponse reduce_amount_of_item(uint32_t inventory_idx);

    std::vector<ItemInfoWithAmount> list_items() const;
};

#endif  // __INVENTORY_H__
