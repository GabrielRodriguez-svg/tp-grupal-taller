#ifndef __PRICES_CONFIG_H__
#define __PRICES_CONFIG_H__

#include <map>
#include <utility>

#include "../entity/animal_type.h"
#include "../protocol/inventory/crop_type.h"
#include "../protocol/inventory/decoration_type.h"
#include "../protocol/inventory/ore_type.h"
#include "../protocol/inventory/product_type.h"
#include "../protocol/inventory/seed_type.h"

#include "price_config.h"

class PricesConfig {
private:
    std::map<ItemDecorationType, PriceConfig> decorations_prices;
    std::map<OreType, PriceConfig> ores_prices;
    std::map<AnimalType, PriceConfig> animals_prices;
    std::map<CropType, PriceConfig> crops_prices;  // precios base; se multiplican por calidad
    std::map<SeedType, PriceConfig> seeds_prices;
    std::map<ProductType, PriceConfig> products_prices;  // precio de la leche y los huevos
    PriceConfig chest_price{50};

public:
    // las tablas llegan completas desde el loader (un valor por cada tipo)
    PricesConfig(std::map<ItemDecorationType, PriceConfig>&& decorations_prices,
                 std::map<OreType, PriceConfig>&& ores_prices,
                 std::map<AnimalType, PriceConfig>&& animals_prices,
                 std::map<CropType, PriceConfig>&& crops_prices,
                 std::map<SeedType, PriceConfig>&& seeds_prices,
                 std::map<ProductType, PriceConfig>&& products_prices,
                 PriceConfig chest_price = PriceConfig{50});

    // En todos los getters: lanza std::out_of_range si el tipo no está en la tabla.
    PriceConfig get_price_of_decoration(const ItemDecorationType& decoration) const;
    PriceConfig get_price_of_ore(const OreType& ore) const;
    PriceConfig get_price_of_animal(const AnimalType& animal) const;
    PriceConfig get_price_of_crop(const CropType& crop) const;
    PriceConfig get_price_of_seed(const SeedType& seed) const;
    PriceConfig get_price_of_product(const ProductType& product) const;
    PriceConfig get_price_of_chest() const;
};

#endif  // __PRICES_CONFIG_H__
