#include "watering_can.h"

#include "common/constants.h"
#include "server/game/action_result_game.h"
#include "server/game/entity/player/player.h"


ItemInfo WateringCan::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(tool_type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

Quality WateringCan::get_quality() const { return Quality::Base; }

ItemType WateringCan::get_type() const { return item_type; }

uint8_t WateringCan::get_tool_type() const { return static_cast<uint8_t>(tool_type); }

ActionResultGame WateringCan::use(Context& context) {
    if (context.player.can_use_tool(energy_cost())) {
        auto res = context.world.water_plant(context.player.get_actual_location().zone,
                                             context.tile_target);
        if (res == ActionResultGame::OK) {
            context.player.start_using_tool();
        }
        return res;
    }
    return ActionResultGame::NOT_ENOUGH_ENERGY;
}

uint16_t WateringCan::energy_cost() const { return WATERING_CAN_ENERGY; }

std::unique_ptr<Item> WateringCan::clone() const { return std::make_unique<WateringCan>(*this); }
