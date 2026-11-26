#include "game/item_catalog.h"

#include <array>
#include <utility>

#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/tool_type.h"

namespace {
constexpr uint8_t TOOL = static_cast<uint8_t>(ItemType::TOOL);

constexpr std::array<std::pair<uint16_t, const char*>, 4> SPRITES = {{
        {ItemCatalog::key(TOOL, static_cast<uint8_t>(ToolType::PICKAXE)),
         ASSETS_DIR "/items/pickaxe.png"},
        {ItemCatalog::key(TOOL, static_cast<uint8_t>(ToolType::SHOVEL)),
         ASSETS_DIR "/items/shovel.png"},
        {ItemCatalog::key(TOOL, static_cast<uint8_t>(ToolType::SWORD)),
         ASSETS_DIR "/items/sword.png"},
        {ItemCatalog::key(TOOL, static_cast<uint8_t>(ToolType::WATERING_CAN)),
         ASSETS_DIR "/items/watering_can.png"},
}};
}  // namespace

ItemCatalog::ItemCatalog(SDL2pp::Renderer& renderer): textures() {
    for (const auto& [item_key, path]: SPRITES) {
        textures.emplace(item_key, SDL2pp::Texture(renderer, path));
    }
}

SDL2pp::Texture* ItemCatalog::texture(const ItemInfo& item) {
    const auto found = textures.find(key(item.item_type, item.subtype));
    return found == textures.end() ? nullptr : &found->second;
}
