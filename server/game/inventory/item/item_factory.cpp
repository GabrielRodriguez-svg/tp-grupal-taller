#include "item_factory.h"

#include "common/protocol/inventory/tool_type.h"
#include "server/game/inventory/item/chest_item.h"
#include "server/game/inventory/item/crop/crop.h"
#include "server/game/inventory/item/decoration/decoration.h"
#include "server/game/inventory/item/ore/ore.h"
#include "server/game/inventory/item/product/product.h"
#include "server/game/inventory/item/seed/seed.h"
#include "server/game/inventory/item/tool/pickaxe.h"
#include "server/game/inventory/item/tool/shovel.h"
#include "server/game/inventory/item/tool/sword.h"
#include "server/game/inventory/item/tool/watering_can.h"


namespace {

std::unique_ptr<Item> make_tool(uint8_t subtype) {
    switch (static_cast<ToolType>(subtype)) {
        case ToolType::PICKAXE:
            return std::make_unique<Pickaxe>();
        case ToolType::SHOVEL:
            return std::make_unique<Shovel>();
        case ToolType::SWORD:
            return std::make_unique<Sword>();
        case ToolType::WATERING_CAN:
            return std::make_unique<WateringCan>();
    }
    return nullptr;
}

}  // namespace


std::unique_ptr<Item> make_item(const ItemInfo& info) {
    switch (static_cast<ItemType>(info.item_type)) {
        case ItemType::CROP:
            return std::make_unique<Crop>(static_cast<CropType>(info.subtype),
                                          static_cast<Quality>(info.quality));
        case ItemType::SEED:
            return std::make_unique<Seed>(static_cast<SeedType>(info.subtype));
        case ItemType::ORE:
            return std::make_unique<Ore>(static_cast<OreType>(info.subtype));
        case ItemType::ANIMAL_PRODUCT:
            return std::make_unique<Product>(static_cast<ProductType>(info.subtype));
        case ItemType::DECORATION:
            return std::make_unique<Decoration>(static_cast<ItemDecorationType>(info.subtype));
        case ItemType::TOOL:
            return make_tool(info.subtype);
        case ItemType::NONE:
            return nullptr;
        case ItemType::CHEST:
            return std::make_unique<ChestItem>();
    }
    return nullptr;
}
