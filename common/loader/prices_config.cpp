#include "prices_config.h"

#include <map>
#include <utility>

#include "common/entity/animal_type.h"
#include "common/loader/price_config.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/decoration_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/seed_type.h"

PricesConfig::PricesConfig(std::map<ItemDecorationType, PriceConfig>&& decorations_prices,
                           std::map<OreType, PriceConfig>&& ores_prices,
                           std::map<AnimalType, PriceConfig>&& animals_prices,
                           std::map<CropType, PriceConfig>&& crops_prices,
                           std::map<SeedType, PriceConfig>&& seeds_prices,
                           std::map<ProductType, PriceConfig>&& products_prices,
                           PriceConfig chest_price):
        decorations_prices(std::move(decorations_prices)),
        ores_prices(std::move(ores_prices)),
        animals_prices(std::move(animals_prices)),
        crops_prices(std::move(crops_prices)),
        seeds_prices(std::move(seeds_prices)),
        products_prices(std::move(products_prices)),
        chest_price(chest_price) {}

PriceConfig PricesConfig::get_price_of_decoration(const ItemDecorationType& decoration) const {
    return decorations_prices.at(decoration);
}

PriceConfig PricesConfig::get_price_of_ore(const OreType& ore) const { return ores_prices.at(ore); }

PriceConfig PricesConfig::get_price_of_animal(const AnimalType& animal) const {
    return animals_prices.at(animal);
}

PriceConfig PricesConfig::get_price_of_crop(const CropType& crop) const {
    return crops_prices.at(crop);
}

PriceConfig PricesConfig::get_price_of_seed(const SeedType& seed) const {
    return seeds_prices.at(seed);
}

PriceConfig PricesConfig::get_price_of_product(const ProductType& product) const {
    return products_prices.at(product);
}

PriceConfig PricesConfig::get_price_of_chest() const { return chest_price; }
