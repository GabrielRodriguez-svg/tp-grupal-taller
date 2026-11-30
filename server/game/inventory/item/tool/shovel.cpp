#include "shovel.h"

#include <cstdint>
#include <memory>

#include "common/constants.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/entity/player/player.h"
#include "server/game/inventory/item/item.h"
#include "server/game/world.h"


ItemInfo Shovel::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(tool_type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

Quality Shovel::get_quality() const { return Quality::Base; }


ItemType Shovel::get_type() const { return item_type; }

uint8_t Shovel::get_tool_type() const { return static_cast<uint8_t>(tool_type); }

ActionResultGame Shovel::use(Context& context) {
    if (context.player.can_use_tool(energy_cost())) {
        auto res =
                context.world.till(context.player.get_actual_location().zone, context.tile_target);
        if (res == ActionResultGame::OK) {
            context.player.spend_energy(energy_cost());
            context.player.start_using_tool();
        }
        return res;
    }
    return ActionResultGame::NOT_ENOUGH_ENERGY;
}

uint16_t Shovel::energy_cost() const { return SHOVEL_ENERGY; }

std::unique_ptr<Item> Shovel::clone() const { return std::make_unique<Shovel>(*this); }
