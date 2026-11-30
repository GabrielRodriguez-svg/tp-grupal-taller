#include "decoration.h"

#include <cstdint>
#include <memory>

#include "common/protocol/inventory/decoration_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/entity/player/player.h"
#include "server/game/inventory/item/item.h"
#include "server/game/world.h"


ItemDecorationType Decoration::get_deco_type() const { return deco_type; }

ItemType Decoration::get_type() const { return item_type; }

Quality Decoration::get_quality() const { return Quality::Base; }

ItemInfo Decoration::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(deco_type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

ActionResultGame Decoration::use(Context& context) {
    return context.world.place_decoration(context.player.get_actual_location().zone,
                                          context.tile_target, std::make_unique<Decoration>(*this));
}

std::unique_ptr<Item> Decoration::clone() const { return std::make_unique<Decoration>(*this); }
