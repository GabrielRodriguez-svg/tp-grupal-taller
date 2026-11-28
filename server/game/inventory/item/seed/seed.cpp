#include "seed.h"

#include <memory>

Seed::Seed(SeedType seed_type): seed_type(seed_type) {}

SeedType Seed::get_seed_type() const { return seed_type; }

ItemType Seed::get_type() const { return item_type; }

ItemInfo Seed::get_info() const {
    return ItemInfo{.item_type = static_cast<uint8_t>(item_type),
                    .subtype = static_cast<uint8_t>(seed_type),
                    .quality = static_cast<uint8_t>(quality)};
}

Quality Seed::get_quality() const { return quality; }

bool Seed::use(Context& context) {
    return true;  // to do: plantar la semilla en el tile
}

std::unique_ptr<Item> Seed::clone() const { return std::make_unique<Seed>(*this); }
