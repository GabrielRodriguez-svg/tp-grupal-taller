#include "pickaxe.h"

#include <cstdint>
#include <memory>
#include <utility>

#include "common/constants.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/entity/player/player.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/item/item.h"
#include "server/game/world.h"


ItemInfo Pickaxe::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(tool_type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

Quality Pickaxe::get_quality() const { return Quality::Base; }

ItemType Pickaxe::get_type() const { return item_type; }

uint8_t Pickaxe::get_tool_type() const { return static_cast<uint8_t>(tool_type); }

ActionResultGame Pickaxe::use(Context& context) {
    if (context.player.can_use_tool(energy_cost())) {
        // si el inventario está lleno
        if (context.player.is_inventory_full()) {
            return ActionResultGame::INVENTORY_FULL;
        }

        // si no hay ore o ese ore no entra tampoco apilando en algun slot
        auto ore = context.world.type_of_ore_at(context.player.get_actual_location().zone,
                                                context.player.get_actual_location().subzone,
                                                context.tile_target);
        if (!ore) {
            return ActionResultGame::INVALID_TARGET;
        }
        if (!context.player.can_put_in(ItemType::ORE, static_cast<uint8_t>(ore.value()),
                                       Quality::Base)) {
            return ActionResultGame::INVENTORY_FULL;
        }

        // entra, entonces lo extraemos
        auto&& pair = context.world.extract_ore(context.player.get_actual_location().zone,
                                                context.player.get_actual_location().subzone,
                                                context.tile_target);

        if (pair.first == ActionResultGame::OK) {
            if (pair.second != nullptr) {
                context.player.add_item(std::move(pair.second), ONE_UNIT);
            }
            context.player.spend_energy(energy_cost());
            context.player.start_using_tool();
        }
        return pair.first;
    }
    return ActionResultGame::NOT_ENOUGH_ENERGY;
}

uint16_t Pickaxe::energy_cost() const { return PICKAXE_ENERGY; }

std::unique_ptr<Item> Pickaxe::clone() const { return std::make_unique<Pickaxe>(*this); }
