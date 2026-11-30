#ifndef __INVENTORY_H__
#define __INVENTORY_H__

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include "../context.h"
#include "./item/item.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"

#include "inventory_status.h"

static constexpr uint32_t MAX_STACKED = 50;
static constexpr uint32_t NO_AMOUNT = 0;
static constexpr uint8_t TOOL_AMOUNT = 1;
static constexpr uint8_t ONE_UNIT = 1;

static constexpr uint8_t DEFAULT_PLAYER_INVENTORY_SIZE = 9;

struct Slot {
    std::unique_ptr<Item> item = nullptr;
    uint8_t amount = 0;
};


class Inventory {
private:
    std::vector<Slot> slots;

    uint32_t empty_slots() const;

    // retorna un indice donde dado el item recibido por parámetro, busca en todos los slots
    // si ya existe y si tiene espacio en su stack; retorna dado indice donde se ubique tal slot
    // sea un slot válido vacío nuevo o uno donde entre con el slot ya disponible
    std::optional<uint8_t> find_index_for_item(const std::unique_ptr<Item>& item) const;

    std::optional<uint8_t> find_empty_slot() const;

    bool tool_repeated(const std::unique_ptr<Item>& item) const;

    InventoryResponse is_valid(const std::unique_ptr<Item>& item,
                               const uint32_t amount_to_stack) const;

    bool are_equals(const std::unique_ptr<Item>& item_a, const std::unique_ptr<Item>& item_b) const;

    bool put_item_into_empty_slot(std::unique_ptr<Item>&& item, uint32_t amount_to_add);

    InventoryResponse add_if_item_is_tool(std::unique_ptr<Item>&& item);

    InventoryResponse add_if_item_is_not_tool(std::unique_ptr<Item>&& item, uint32_t amount_to_add);

public:
    explicit Inventory(uint32_t inventory_size = DEFAULT_PLAYER_INVENTORY_SIZE);


    // agrega un item dependiendo el caso:
    // 1. El item ya estaba agregado y cabía en ese slot entonces se guarda en el mismo
    // 2. El item estaba y no entraba o no estaba; entonces busca un slot vacío y lo ubíca
    // ahí mismo si entre si todo sale bien retorna un OK; de lo contrario el error correspondiente.
    InventoryResponse add_item(std::unique_ptr<Item>&& item, const uint32_t amount_to_stack);

    // agrega un item en una posición específica del inventario
    // retorna OK si se pudo agregar exitosamente; de lo contrario una respuesta acorde a lo que
    // sucedió. Si el item recibido es nulo (no hay ningún item) retorna la respuesta acorde
    InventoryResponse add_item_at_index(std::unique_ptr<Item>&& item, const uint8_t inventory_idx,
                                        const uint32_t amount_to_stack);

    // usa el item correspondiente del indice;
    // si no hay ningun item en el slot del índice o el item no puede usarse en el contexto pedido
    // retorna false. Si se pudo usar retorna true y se resta 1 al amount del item si el mismo
    // no es una herramienta
    ActionResultGame use_item(const uint8_t inventory_idx, Context& context);

    std::pair<std::unique_ptr<Item>, uint16_t> take_out_item(const uint8_t slot_idx,
                                                             const uint16_t amount);

    // Reduce la cantidad del item; si es tool siempre va a ser 1, pero nunca se borran
    // si es cualquier otro objeto apilable le reduce la cantidad. Si era 1 anteriormente
    // también se lo elimina del inventario
    InventoryResponse reduce_amount_of_item(uint8_t inventory_idx, const uint32_t amount_to_reduce);

    bool is_full() const;

    // son consultas de solo 1 item.
    bool can_put_in(const std::unique_ptr<Item>& item) const;
    bool can_put_in(const ItemInfo& info) const;

    InventoryResponse swap_slots(const uint8_t slot_a, const uint8_t slot_b);

    // lista los ítems en formato item, cantidad (correspondiente al stack que guarda ese item)
    std::vector<SlotInfo> list_items() const;
};

#endif  // __INVENTORY_H__
