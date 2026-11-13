#include "seed.h"

Seed::Seed(SeedType seed_type, uint8_t water_per_day, uint8_t days_to_harves):
        seed_type(seed_type), water_per_day(water_per_day), days_to_harvest(days_to_harves) {}

SeedType Seed::get_seed_type() const { return seed_type; }

ItemType Seed::get_type() const { return item_type; }

ItemInfo Seed::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(seed_type),
                    .quality = static_cast<uint8_t>(quality)};
}
