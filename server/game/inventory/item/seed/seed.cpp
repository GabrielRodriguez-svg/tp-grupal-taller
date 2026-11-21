#include "seed.h"

Seed::Seed(SeedType seed_type): seed_type(seed_type) {}

SeedType Seed::get_seed_type() const { return seed_type; }

ItemType Seed::get_type() const { return item_type; }

ItemInfo Seed::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(seed_type),
                    .quality = static_cast<uint8_t>(quality)};
}

Quality Seed::get_quality() const { return quality; }
