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

#endif
