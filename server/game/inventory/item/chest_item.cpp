#include "chest_item.h"

#include "common/map/zone_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/entity/player/player.h"
#include "server/game/world.h"

ItemType ChestItem::get_type() const { return ItemType::CHEST; }

ItemInfo ChestItem::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(ItemType::CHEST),
                    .subtype = 0,
                    .quality = static_cast<uint8_t>(Quality::Base)};
}

Quality ChestItem::get_quality() const { return Quality::Base; }

ActionResultGame ChestItem::use(Context& context) {
    return context.world.place_chest(context.player.get_actual_location().zone,
                                     context.tile_target);
}

std::unique_ptr<Item> ChestItem::clone() const { return std::make_unique<ChestItem>(*this); }
