#include "game/item_catalog.h"

#include <algorithm>
#include <array>
#include <utility>

#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/tool_type.h"
#include "game/decoration_cells.h"
#include "game/ore_cells.h"

static constexpr const char* CROPS_SHEET_PATH = ASSETS_DIR "/items/crops.png";
static constexpr const char* CHEST_PATH = ASSETS_DIR "/items/chest.png";

static constexpr int CELL = 16;
static constexpr int SHEET_ROW_HEIGHT = 32;
static constexpr int SEED_COLUMN = 7;
static constexpr int FIRST_CROP_COLUMN = 8;
static constexpr int QUALITY_COUNT = 5;
static constexpr int PLANT_COUNT = 4;

static constexpr std::array<std::pair<ToolType, const char*>, 4> TOOL_SPRITES = {{
        {ToolType::PICKAXE, ASSETS_DIR "/items/pickaxe.png"},
        {ToolType::SHOVEL, ASSETS_DIR "/items/shovel.png"},
        {ToolType::SWORD, ASSETS_DIR "/items/sword.png"},
        {ToolType::WATERING_CAN, ASSETS_DIR "/items/watering_can.png"},
}};

static constexpr std::array<std::pair<ProductType, const char*>, 2> PRODUCT_SPRITES = {{
        {ProductType::MILK, ASSETS_DIR "/items/milk.png"},
        {ProductType::EGG, ASSETS_DIR "/items/egg.png"},
}};

ItemCatalog::ItemCatalog(SDL2pp::Renderer& renderer):
        tools(),
        products(),
        crops_sheet(renderer, CROPS_SHEET_PATH),
        ores_sheet(renderer, OreCells::SHEET_PATH),
        chest(renderer, CHEST_PATH),
        furniture_sheet(renderer, DecorationCells::SHEET_PATH) {
    for (const auto& [tool, path]: TOOL_SPRITES) {
        tools.emplace(static_cast<uint8_t>(tool), SDL2pp::Texture(renderer, path));
    }
    for (const auto& [product, path]: PRODUCT_SPRITES) {
        products.emplace(static_cast<uint8_t>(product), SDL2pp::Texture(renderer, path));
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
        case ItemType::ORE:
            return ore_sprite(item.subtype);
        case ItemType::ANIMAL_PRODUCT:
            return product_sprite(item.subtype);
        case ItemType::CHEST:
            return whole_sprite(chest);
        case ItemType::DECORATION:
            return decoration_sprite(item.subtype);
        default:
            return std::nullopt;
    }
}

// private methods

ItemCatalog::Sprite ItemCatalog::whole_sprite(SDL2pp::Texture& texture) {
    return Sprite{&texture, SDL2pp::Rect(0, 0, texture.GetWidth(), texture.GetHeight())};
}

std::optional<ItemCatalog::Sprite> ItemCatalog::tool_sprite(uint8_t subtype) {
    const auto found = tools.find(subtype);
    if (found == tools.end()) {
        return std::nullopt;
    }
    return whole_sprite(found->second);
}

std::optional<ItemCatalog::Sprite> ItemCatalog::product_sprite(uint8_t subtype) {
    const auto found = products.find(subtype);
    if (found == products.end()) {
        return std::nullopt;
    }
    return whole_sprite(found->second);
}

std::optional<ItemCatalog::Sprite> ItemCatalog::plant_sprite(uint8_t column, uint8_t subtype) {
    if (subtype >= PLANT_COUNT) {
        return std::nullopt;
    }
    return Sprite{&crops_sheet,
                  SDL2pp::Rect(column * CELL, subtype * SHEET_ROW_HEIGHT + CELL, CELL, CELL)};
}

std::optional<ItemCatalog::Sprite> ItemCatalog::ore_sprite(uint8_t subtype) {
    const std::optional<SDL2pp::Rect> cell = OreCells::cell_of(subtype);
    if (!cell) {
        return std::nullopt;
    }
    return Sprite{&ores_sheet, *cell};
}

std::optional<ItemCatalog::Sprite> ItemCatalog::decoration_sprite(uint8_t subtype) {
    const std::optional<SDL2pp::Rect> cell = DecorationCells::cell_of(subtype);
    if (!cell) {
        return std::nullopt;
    }
    return Sprite{&furniture_sheet, *cell};
}
