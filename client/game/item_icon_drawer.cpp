#include "game/item_icon_drawer.h"

#include <algorithm>
#include <optional>

ItemIconDrawer::ItemIconDrawer(SDL2pp::Renderer& renderer): catalog(renderer) {}

void ItemIconDrawer::draw(SDL2pp::Renderer& renderer, const ItemInfo& item,
                          const SDL2pp::Rect& area) {
    const std::optional<ItemCatalog::Sprite> sprite = catalog.sprite(item);
    if (!sprite) {
        return;
    }

    const int longest_side = std::max(sprite->source.w, sprite->source.h);
    const int target_side = std::min(area.w, area.h);
    const int width = sprite->source.w * target_side / longest_side;
    const int height = sprite->source.h * target_side / longest_side;

    renderer.Copy(*sprite->texture, sprite->source,
                  SDL2pp::Rect(area.x + (area.w - width) / 2, area.y + (area.h - height) / 2, width,
                               height));
}
