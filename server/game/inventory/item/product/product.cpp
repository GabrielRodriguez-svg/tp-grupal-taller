#include "product.h"

#include <cstdint>
#include <memory>

#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/inventory/item/item.h"


ItemType Product::get_type() const { return item_type; }

ItemInfo Product::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(type),
                    .quality = static_cast<uint8_t>(get_quality())};
}

Quality Product::get_quality() const { return Quality::Base; }

ActionResultGame Product::use(Context& context) {
    // no se puede usar los productos
    // solo se venden!
    return ActionResultGame::NOT_ALLOWED_HERE;
}

std::unique_ptr<Item> Product::clone() const { return std::make_unique<Product>(*this); }
