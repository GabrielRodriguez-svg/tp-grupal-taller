#include "ore.h"

#include <cstdint>
#include <memory>

#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/inventory/item/item.h"


OreType Ore::get_ore_type() const { return type; }

ItemType Ore::get_type() const { return item_type; }

Quality Ore::get_quality() const { return Quality::Base; }

ItemInfo Ore::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

ActionResultGame Ore::use(Context& context) {
    // intentar usar un ore como herramienta u otro item no es válido
    // el ore únicamente se vende!
    return ActionResultGame::NOT_ALLOWED_HERE;
}

std::unique_ptr<Item> Ore::clone() const { return std::make_unique<Ore>(*this); }
