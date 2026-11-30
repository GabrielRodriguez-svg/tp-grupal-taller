#include "../../../../server/game/market/merchant_rules.h"

#include <gtest/gtest.h>

#include "../../../../common/protocol/inventory/crop_type.h"
#include "../../../../common/protocol/inventory/decoration_type.h"
#include "../../../../common/protocol/inventory/ore_type.h"
#include "../../../../common/protocol/inventory/product_type.h"
#include "../../../../common/protocol/inventory/seed_type.h"
#include "../../../../common/protocol/inventory/tool_type.h"

TEST(MerchantBuys, PierreBuysCrops) {
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    EXPECT_TRUE(merchant_buys(NpcType::PIERRE, pumpkin));
}

TEST(MerchantBuys, ClintDoesNotBuyCrops) {
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    EXPECT_FALSE(merchant_buys(NpcType::CLINT, pumpkin));
}

TEST(MerchantBuys, ClintBuysOres) {
    CatalogEntry gold{ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)};

    EXPECT_TRUE(merchant_buys(NpcType::CLINT, gold));
}

TEST(MerchantBuys, PierreBuysAnimalProducts) {
    CatalogEntry milk{ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(ProductType::MILK)};

    EXPECT_TRUE(merchant_buys(NpcType::PIERRE, milk));
}

TEST(MerchantBuys, PierreDoesNotBuyOres) {
    CatalogEntry gold{ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)};

    EXPECT_FALSE(merchant_buys(NpcType::PIERRE, gold));
}

TEST(MerchantBuys, ClintDoesNotBuyAnimalProducts) {
    CatalogEntry egg{ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(ProductType::EGG)};

    EXPECT_FALSE(merchant_buys(NpcType::CLINT, egg));
}

TEST(MerchantBuys, PierreDoesNotBuySeeds) {
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::POTATO)};

    EXPECT_FALSE(merchant_buys(NpcType::PIERRE, seed));
}

TEST(MerchantBuys, PierreDoesNotBuyTools) {
    CatalogEntry pickaxe{ItemType::TOOL, static_cast<uint8_t>(ToolType::PICKAXE)};

    EXPECT_FALSE(merchant_buys(NpcType::PIERRE, pickaxe));
}

TEST(MerchantBuys, RobinBuysNothing) {
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    EXPECT_FALSE(merchant_buys(NpcType::ROBIN, pumpkin));
}


/********/

TEST(MerchantSells, PierreSellsSeeds) {
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::PUMPKIN)};

    EXPECT_TRUE(merchant_sells(NpcType::PIERRE, seed));
}

TEST(MerchantSells, RobinSellsDecorations) {
    CatalogEntry lamp{ItemType::DECORATION, static_cast<uint8_t>(ItemDecorationType::LAMP)};

    EXPECT_TRUE(merchant_sells(NpcType::ROBIN, lamp));
}

TEST(MerchantSells, RobinSellsChests) {
    CatalogEntry chest{ItemType::CHEST, 0};

    EXPECT_TRUE(merchant_sells(NpcType::ROBIN, chest));
}

TEST(MerchantSells, PierreDoesNotSellCrops) {
    CatalogEntry pumpkin{ItemType::CROP, static_cast<uint8_t>(CropType::PUMPKIN)};

    EXPECT_FALSE(merchant_sells(NpcType::PIERRE, pumpkin));
}

TEST(MerchantSells, RobinDoesNotSellSeeds) {
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::POTATO)};

    EXPECT_FALSE(merchant_sells(NpcType::ROBIN, seed));
}

TEST(MerchantSells, ClintSellsNothing) {
    CatalogEntry seed{ItemType::SEED, static_cast<uint8_t>(SeedType::POTATO)};
    CatalogEntry lamp{ItemType::DECORATION, static_cast<uint8_t>(ItemDecorationType::LAMP)};

    EXPECT_FALSE(merchant_sells(NpcType::CLINT, seed));
    EXPECT_FALSE(merchant_sells(NpcType::CLINT, lamp));
}

TEST(MerchantSells, NobodySellsTools) {
    CatalogEntry shovel{ItemType::TOOL, static_cast<uint8_t>(ToolType::SHOVEL)};

    EXPECT_FALSE(merchant_sells(NpcType::PIERRE, shovel));
    EXPECT_FALSE(merchant_sells(NpcType::ROBIN, shovel));
}
