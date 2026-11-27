#include "game/item_catalog.h"

#include <algorithm>
#include <array>
#include <utility>

#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/tool_type.h"

namespace {
constexpr const char* CROPS_SHEET_PATH = ASSETS_DIR "/items/crops.png";

constexpr int CELL = 16;
constexpr int SHEET_ROW_HEIGHT = 32;
constexpr int SEED_COLUMN = 7;
constexpr int FIRST_CROP_COLUMN = 8;
constexpr int QUALITY_COUNT = 5;
constexpr int PLANT_COUNT = 4;

constexpr std::array<std::pair<ToolType, const char*>, 4> TOOL_SPRITES = {{
        {ToolType::PICKAXE, ASSETS_DIR "/items/pickaxe.png"},
        {ToolType::SHOVEL, ASSETS_DIR "/items/shovel.png"},
        {ToolType::SWORD, ASSETS_DIR "/items/sword.png"},
        {ToolType::WATERING_CAN, ASSETS_DIR "/items/watering_can.png"},
}};
}  // namespace

ItemCatalog::ItemCatalog(SDL2pp::Renderer& renderer):
        tools(), crops_sheet(renderer, CROPS_SHEET_PATH) {
    for (const auto& [tool, path]: TOOL_SPRITES) {
        tools.emplace(static_cast<uint8_t>(tool), SDL2pp::Texture(renderer, path));
    }
}

std::optional<ItemCatalog::Sprite> ItemCatalog::sprite(const ItemInfo& item) {
    switch (static_cast<ItemType>(item.item_type)) {
        case ItemType::TOOL:
            return tool_sprite(item.subtype);
        case ItemType::SEED:
            return plant_sprite(SEED_COLUMN, item.subtype);
        case ItemType::CROP:
            return plant_sprite(FIRST_CROP_COLUMN + std::min<int>(item.quality, QUALITY_COUNT - 1),
                                item.subtype);
        default:
            return std::nullopt;
    }
}

// private methods

std::optional<ItemCatalog::Sprite> ItemCatalog::tool_sprite(uint8_t subtype) {
    const auto found = tools.find(subtype);
    if (found == tools.end()) {
        return std::nullopt;
    }
    SDL2pp::Texture& texture = found->second;
    return Sprite{&texture, SDL2pp::Rect(0, 0, texture.GetWidth(), texture.GetHeight())};
}

std::optional<ItemCatalog::Sprite> ItemCatalog::plant_sprite(uint8_t column, uint8_t subtype) {
    if (subtype >= PLANT_COUNT) {
        return std::nullopt;
    }
    return Sprite{&crops_sheet,
                  SDL2pp::Rect(column * CELL, subtype * SHEET_ROW_HEIGHT + CELL, CELL, CELL)};
}
