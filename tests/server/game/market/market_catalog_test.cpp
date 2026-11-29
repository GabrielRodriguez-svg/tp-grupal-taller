#include <gtest/gtest.h>

#include "../../../../server/game/market/market.h"
#include "market_test_helpers.h"


TEST(MarketCatalog, PierreListsTheSeedsHeSellsAndTheCropsHeBuys) {
    Market market(full_test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});

    auto text = market.catalog(NpcType::PIERRE);

    EXPECT_EQ(text,
              "Pierre vende: green_onion 10, potato 15, pumpkin 20, strawberry 12. "
              "Pierre compra: green_onion 25, potato 40, pumpkin 50, strawberry 30.");
}

TEST(MarketCatalog, AMerchanSaysWhenTheyHaveNothingToSell) {
    Market market(full_test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});

    auto text = market.catalog(NpcType::CLINT);

    EXPECT_EQ(text, "Clint no tiene nada para ofrecerte.");
}
