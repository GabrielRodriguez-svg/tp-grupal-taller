#include "crop.h"

#include <cstdint>
#include <memory>

#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/inventory/item/item.h"

Crop::Crop(CropType crop_type, Quality quality): crop_type(crop_type), quality(quality) {}

CropType Crop::get_crop_type() const { return crop_type; }

ItemType Crop::get_type() const { return item_type; }

Quality Crop::get_quality() const { return quality; }

ItemInfo Crop::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(crop_type),
                    .quality = static_cast<uint8_t>(quality)};
}

ActionResultGame Crop::use(Context& context) {
    // querer usar una cosecha en un contexto no está permitido
    // solo se venden!
    return ActionResultGame::NOT_ALLOWED_HERE;
}

std::unique_ptr<Item> Crop::clone() const { return std::make_unique<Crop>(*this); }
