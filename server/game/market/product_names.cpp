#include "product_names.h"

#include <map>

#include "../../../common/protocol/inventory/crop_type.h"
#include "../../../common/protocol/inventory/decoration_type.h"
#include "../../../common/protocol/inventory/ore_type.h"
#include "../../../common/protocol/inventory/product_type.h"
#include "../../../common/protocol/inventory/seed_type.h"

namespace {

CatalogEntry seed(SeedType type) {
    return CatalogEntry{ItemType::SEED, static_cast<uint8_t>(type)};
}

CatalogEntry decoration(ItemDecorationType type) {
    return CatalogEntry{ItemType::DECORATION, static_cast<uint8_t>(type)};
}

const std::map<std::string, CatalogEntry> BUYABLE_PRODUCTS = {
        {"strawberry", seed(SeedType::STRAWBERRY)},
        {"green_onion", seed(SeedType::GREEN_ONION)},
        {"potato", seed(SeedType::POTATO)},
        {"pumpkin", seed(SeedType::PUMPKIN)},
        {"chair", decoration(ItemDecorationType::CHAIR)},
        {"small_table", decoration(ItemDecorationType::SMALL_TABLE)},
        {"table", decoration(ItemDecorationType::TABLE)},
        {"armchair", decoration(ItemDecorationType::ARMCHAIR)},
        {"library", decoration(ItemDecorationType::LIBRARY)},
        {"dresser", decoration(ItemDecorationType::DRESSER)},
        {"pot", decoration(ItemDecorationType::POT)},
        {"lamp", decoration(ItemDecorationType::LAMP)},
        {"small_rug", decoration(ItemDecorationType::SMALL_RUG)},
        {"large_rug", decoration(ItemDecorationType::LARGE_RUG)},
        {"fire_place", decoration(ItemDecorationType::FIRE_PLACE)},
        {"piano", decoration(ItemDecorationType::PIANO)},
        {"tv", decoration(ItemDecorationType::TV)},
        {"picture_ledge", decoration(ItemDecorationType::PICTURE_LEDGE)},
        {"chest", CatalogEntry{ItemType::CHEST, 0}},
};

CatalogEntry crop(CropType type) {
    return CatalogEntry{ItemType::CROP, static_cast<uint8_t>(type)};
}

CatalogEntry ore(OreType type) { return CatalogEntry{ItemType::ORE, static_cast<uint8_t>(type)}; }

CatalogEntry animal_product(ProductType type) {
    return CatalogEntry{ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(type)};
}

const std::map<std::string, CatalogEntry> SELLABLE_PRODUCTS = {
        {"strawberry", crop(CropType::STRAWBERRY)},
        {"green_onion", crop(CropType::GREEN_ONION)},
        {"potato", crop(CropType::POTATO)},
        {"pumpkin", crop(CropType::PUMPKIN)},
        {"coal", ore(OreType::COAL)},
        {"lapis_lazuli", ore(OreType::LAPIS_LAZULI)},
        {"silver", ore(OreType::SILVER)},
        {"gold", ore(OreType::GOLD)},
        {"milk", animal_product(ProductType::MILK)},
        {"egg", animal_product(ProductType::EGG)},
};

}  // namespace


std::optional<CatalogEntry> product_to_buy(const std::string& name) {
    auto it = BUYABLE_PRODUCTS.find(name);
    if (it == BUYABLE_PRODUCTS.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::optional<CatalogEntry> product_to_sell(const std::string& name) {
    auto it = SELLABLE_PRODUCTS.find(name);
    if (it == SELLABLE_PRODUCTS.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<std::string> buyable_product_names() {
    std::vector<std::string> names;
    for (const auto& [name, _]: BUYABLE_PRODUCTS) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> sellable_product_names() {
    std::vector<std::string> names;
    for (const auto& [name, _]: SELLABLE_PRODUCTS) {
        names.push_back(name);
    }
    return names;
}
