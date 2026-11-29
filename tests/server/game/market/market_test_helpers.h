#ifndef __MARKET_TEST_HELPERS_H__
#define __MARKET_TEST_HELPERS_H__

#include "../../../../common/loader/prices_config.h"

inline PricesConfig test_prices() {
    return PricesConfig({{ItemDecorationType::LAMP, PriceConfig{25}}},
                        {{OreType::GOLD, PriceConfig{80}}},
                        {{AnimalType::COW, PriceConfig{80}}},
                        {{CropType::PUMPKIN, PriceConfig{50}}},
                        {{SeedType::PUMPKIN, PriceConfig{20}}},
                        {{ProductType::MILK, PriceConfig{30}}});
}

// config con todas las semillas y todos los cultivos
inline PricesConfig full_test_prices() {
    return PricesConfig({}, {}, {},
                        {{CropType::STRAWBERRY, PriceConfig{30}},
                         {CropType::GREEN_ONION, PriceConfig{25}},
                         {CropType::POTATO, PriceConfig{40}},
                         {CropType::PUMPKIN, PriceConfig{50}}},
                        {{SeedType::STRAWBERRY, PriceConfig{12}},
                         {SeedType::GREEN_ONION, PriceConfig{10}},
                         {SeedType::POTATO, PriceConfig{15}},
                         {SeedType::PUMPKIN, PriceConfig{20}}},
                        {});
}

#endif
