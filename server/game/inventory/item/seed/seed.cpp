#include "seed.h"

#include "server/game/entity/player/player.h"
#include "server/game/world.h"

Seed::Seed(SeedType seed_type): seed_type(seed_type) {}

SeedType Seed::get_seed_type() const { return seed_type; }

ItemType Seed::get_type() const { return item_type; }

ItemInfo Seed::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(seed_type),
                    .quality = static_cast<uint8_t>(quality)};
}

Quality Seed::get_quality() const { return quality; }

ActionResultGame Seed::use(Context& context) {
    return context.world.plant(context.player.get_actual_location().zone, context.tile_target,
                               std::make_unique<Seed>(*this));
}

std::unique_ptr<Item> Seed::clone() const { return std::make_unique<Seed>(*this); }
