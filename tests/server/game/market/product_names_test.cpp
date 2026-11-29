#include <gtest/gtest.h>
#include <string>
#include <utility>
#include <vector>

#include "../../../../common/protocol/inventory/crop_type.h"
#include "../../../../common/protocol/inventory/ore_type.h"
#include "../../../../common/protocol/inventory/product_type.h"
#include "../../../../common/protocol/inventory/seed_type.h"
#include "../../../../common/protocol/inventory/decoration_type.h"
#include "../../../../server/game/market/product_names.h"


TEST(ProductToBuy, PumpkinIsTheSeed) {
    auto product = product_to_buy("pumpkin");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::SEED);
    EXPECT_EQ(product->subtype, static_cast<uint8_t>(SeedType::PUMPKIN));
}

TEST(ProductToBuy, PotatoIsTheSeed) {
    auto product = product_to_buy("potato");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::SEED);
    EXPECT_EQ(product->subtype, static_cast<uint8_t>(SeedType::POTATO));
}

TEST(ProductToBuy, StrawberryIsTheSeed) {
    auto product = product_to_buy("strawberry");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::SEED);
    EXPECT_EQ(product->subtype, static_cast<uint8_t>(SeedType::STRAWBERRY));
}

TEST(ProductToBuy, GreenOnionIsTheSeed) {
    auto product = product_to_buy("green_onion");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::SEED);
    EXPECT_EQ(product->subtype, static_cast<uint8_t>(SeedType::GREEN_ONION));
}

TEST(ProductToBuy, AnUnknownNameIsNotAProduct) {
    EXPECT_FALSE(product_to_buy("espada_mágica").has_value());
}

TEST(ProductToBuy, OresCannotBeBought) {
    EXPECT_FALSE(product_to_buy("gold").has_value());
}

TEST(ProductToBuy, EveryDecorationHasItsName) {
    const std::vector<std::pair<std::string, ItemDecorationType>> decorations = {
            {"chair", ItemDecorationType::CHAIR},
            {"small_table", ItemDecorationType::SMALL_TABLE},
            {"table", ItemDecorationType::TABLE},
            {"armchair", ItemDecorationType::ARMCHAIR},
            {"library", ItemDecorationType::LIBRARY},
            {"dresser", ItemDecorationType::DRESSER},
            {"pot", ItemDecorationType::POT},
            {"lamp", ItemDecorationType::LAMP},
            {"small_rug", ItemDecorationType::SMALL_RUG},
            {"large_rug", ItemDecorationType::LARGE_RUG},
            {"fire_place", ItemDecorationType::FIRE_PLACE},
            {"piano", ItemDecorationType::PIANO},
            {"tv", ItemDecorationType::TV},
            {"picture_ledge", ItemDecorationType::PICTURE_LEDGE},
    };

    for (const auto& [name, type]: decorations) {
        auto product = product_to_buy(name);

        ASSERT_TRUE(product.has_value()) << name;
        EXPECT_EQ(product->type, ItemType::DECORATION) << name;
        EXPECT_EQ(product->subtype, static_cast<uint8_t>(type)) << name;
    }
}

TEST(ProductToBuy, ChestIsAProduct) {
    auto product = product_to_buy("chest");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::CHEST);
}


/********/


TEST(ProductToSell, PumpkinIsTheCrop) {
    auto product = product_to_sell("pumpkin");

    ASSERT_TRUE(product.has_value());
    EXPECT_EQ(product->type, ItemType::CROP);
    EXPECT_EQ(product->subtype, static_cast<uint8_t>(CropType::PUMPKIN));
}

TEST(ProductToSell, EveryCropHasItsName) {
    const std::vector<std::pair<std::string, CropType>> crops = {
            {"strawberry", CropType::STRAWBERRY},
            {"green_onion", CropType::GREEN_ONION},
            {"potato", CropType::POTATO},
            {"pumpkin", CropType::PUMPKIN},
    };

    for (const auto& [name, type]: crops) {
        auto product = product_to_sell(name);

        ASSERT_TRUE(product.has_value()) << name;
        EXPECT_EQ(product->type, ItemType::CROP) << name;
        EXPECT_EQ(product->subtype, static_cast<uint8_t>(type)) << name;
    }
}

TEST(ProductToSell, EveryOreHasItsName) {
    const std::vector<std::pair<std::string, OreType>> ores = {
            {"coal", OreType::COAL},
            {"lapis_lazuli", OreType::LAPIS_LAZULI},
            {"silver", OreType::SILVER},
            {"gold", OreType::GOLD},
    };

    for (const auto& [name, type]: ores) {
        auto product = product_to_sell(name);

        ASSERT_TRUE(product.has_value()) << name;
        EXPECT_EQ(product->type, ItemType::ORE) << name;
        EXPECT_EQ(product->subtype, static_cast<uint8_t>(type)) << name;
    }
}

TEST(ProductToSell, MilkAndEggAreAnimalProducts) {
    auto milk = product_to_sell("milk");
    auto egg = product_to_sell("egg");

    ASSERT_TRUE(milk.has_value());
    ASSERT_TRUE(egg.has_value());
    EXPECT_EQ(milk->type, ItemType::ANIMAL_PRODUCT);
    EXPECT_EQ(milk->subtype, static_cast<uint8_t>(ProductType::MILK));
    EXPECT_EQ(egg->type, ItemType::ANIMAL_PRODUCT);
    EXPECT_EQ(egg->subtype, static_cast<uint8_t>(ProductType::EGG));
}

TEST(ProductToSell, DecorationsAndUnknownNamesCannotBeSold) {
    EXPECT_FALSE(product_to_sell("lamp").has_value());
    EXPECT_FALSE(product_to_sell("chest").has_value());
    EXPECT_FALSE(product_to_sell("espada_magica").has_value());
}
