#include "game/dropped_item_sprites.h"

#include <algorithm>
#include <optional>

#include "game/zone_renderer.h"

static constexpr int ICON_SIZE = ZoneRenderer::TILE_SIZE * 3 / 5;

DroppedItemSprites::DroppedItemSprites(SDL2pp::Renderer& renderer): catalog(renderer) {}

void DroppedItemSprites::draw(SDL2pp::Renderer& renderer, const SlotInfo& slot, int x, int y) {
    const std::optional<ItemCatalog::Sprite> sprite = catalog.sprite(slot.info);
    if (!sprite) {
        return;
    }

    const int longest_side = std::max(sprite->source.w, sprite->source.h);
    const int width = sprite->source.w * ICON_SIZE / longest_side;
    const int height = sprite->source.h * ICON_SIZE / longest_side;

    renderer.Copy(*sprite->texture, sprite->source,
                  SDL2pp::Rect(x - width / 2, y - height / 2, width, height));
}
