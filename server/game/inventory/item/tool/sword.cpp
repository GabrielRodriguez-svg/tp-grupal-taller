#include "sword.h"

#include <cstdint>

#include "common/constants.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/entity/player/player.h"


ItemInfo Sword::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(tool_type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

Quality Sword::get_quality() const { return Quality::Base; }

ItemType Sword::get_type() const { return item_type; }

uint8_t Sword::get_tool_type() const { return static_cast<uint8_t>(tool_type); }

ActionResultGame Sword::use(Context& context) {
    if (context.player.can_attack(energy_cost())) {
        // si se puede atacar, se ataca
    }
    return ActionResultGame::NOT_ENOUGH_ENERGY;
}

uint16_t Sword::energy_cost() const { return SWORD_ENERGY; }

std::unique_ptr<Item> Sword::clone() const { return std::make_unique<Sword>(*this); }
