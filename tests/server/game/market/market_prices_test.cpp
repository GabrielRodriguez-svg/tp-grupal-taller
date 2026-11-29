#include <gtest/gtest.h>

#include "../../../../server/game/market/market_prices.h"
#include "../../../../common/protocol/inventory/tool_type.h"

namespace {

PricesConfig test_prices() {
    return PricesConfig({{ItemDecorationType::LAMP, PriceConfig{25}}},
                        {{OreType::GOLD, PriceConfig{80}}},
                        {{AnimalType::COW, PriceConfig{80}}},
                        {{CropType::PUMPKIN, PriceConfig{50}}},
                        {{SeedType::PUMPKIN, PriceConfig{20}}},
                        {{ProductType::MILK, PriceConfig{30}}});
}

}


TEST(UnitBuyPrice, ASeedCostsItsConfiguredPrice) {
    auto prices = test_prices();
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::PUMPKIN)};

    auto price = unit_buy_price(seed, prices);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 20);
}

TEST(UnitBuyPrice, ADecorationCostsItsConfiguredPrice) {
    auto prices = test_prices();
    CatalogEntry lamp{ItemType::DECORATION, static_cast<uint8_t>(ItemDecorationType::LAMP)};

    auto price = unit_buy_price(lamp, prices);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 25);
}

TEST(UnitBuyPrice, ACropCannotBeBought) {
    auto prices = test_prices();
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    EXPECT_FALSE(unit_buy_price(pumpkin, prices).has_value());
}

TEST(UnitBuyPrice, AnOreCannotBeBought) {
    auto prices = test_prices();
    CatalogEntry gold{ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)};

    EXPECT_FALSE(unit_buy_price(gold, prices).has_value());
}


/*******/


TEST(UnitSellPrice, ABaseQualityCropSellsForItsBasePrice) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    auto price = unit_sell_price(pumpkin, Quality::Base, prices, qualities);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 50);
}

TEST(UnitSellPrice, ACropIsMoreExpensiveAccordingToItsQuality) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    auto price = unit_sell_price(pumpkin, Quality::Perfect, prices, qualities);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 400);  // 50*8
}

TEST(UnitSellPrice, AnOreSellsForItsPrice) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry gold{ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)};

    auto price = unit_sell_price(gold, Quality::Base, prices, qualities);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 80);
}

TEST(UnitSellPrice, AnAnimalProductSellsForItsPrice) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry milk{ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(ProductType::MILK)};

    auto price = unit_sell_price(milk, Quality::Base, prices, qualities);

    ASSERT_TRUE(price.has_value());
    EXPECT_EQ(price.value(), 30);
}

TEST(UnitSellPrice, ASeedCannotBeSold) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::PUMPKIN)};

    EXPECT_FALSE(unit_sell_price(seed, Quality::Base, prices, qualities).has_value());
}

TEST(UnitSellPrice, AToolCannotBeSold) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry pickaxe{ItemType::TOOL, static_cast<uint8_t>(ToolType::PICKAXE)};

    EXPECT_FALSE(unit_sell_price(pickaxe, Quality::Base, prices, qualities).has_value());
}

TEST(UnitSellPrice, OnlyCropsDependOnQuality) {
    auto prices = test_prices();
    QualityConfig qualities{1.0, 1.25, 2.0, 4.0, 8.0};
    CatalogEntry gold{ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)};
    CatalogEntry milk{ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(ProductType::MILK)};

    EXPECT_EQ(unit_sell_price(gold, Quality::Perfect, prices, qualities).value(), 80);
    EXPECT_EQ(unit_sell_price(milk, Quality::Perfect, prices, qualities).value(), 30);
}

