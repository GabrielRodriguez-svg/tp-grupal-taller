#include <gtest/gtest.h>

#include "../../../../server/game/market/market.h"
#include "../../../../server/game/inventory/item/crop/crop.h"


#include "market_test_helpers.h"

TEST(MarketBuy, BuyingSeedsChargesTheWalletAndFillsTheInventory) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto result = market.buy(NpcType::PIERRE, "pumpkin", 2, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::OK);
    EXPECT_EQ(wallet.get_amount(), 60u);

    auto items = inventory.list_items();
    
    EXPECT_EQ(items[0].info.item_type, static_cast<uint8_t>(ItemType::SEED));
    EXPECT_EQ(items[0].info.subtype, static_cast<uint8_t>(SeedType::PUMPKIN));
    EXPECT_EQ(items[0].amount, 2);
    EXPECT_EQ(items[1].amount, 0);  // lo demás sigue vacío
}

TEST(MarketBuy, WithoutEnoughMoneyNothingIsBought) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(30);
    Inventory inventory;

    auto result = market.buy(NpcType::PIERRE, "pumpkin", 2, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::NOT_ENOUGH_MONEY);
    EXPECT_EQ(wallet.get_amount(), 30u);
    EXPECT_EQ(inventory.list_items()[0].amount, 0);
}

TEST(MarketBuy, AnHugeAmountDoesNotOverflowThePrice) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    // 20 * 214748365 da 4294967300, que desborda un uint32_t y vuelve a valer 4
    auto result = market.buy(NpcType::PIERRE, "pumpkin", 214748365, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::NOT_ENOUGH_MONEY);
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketBuy, NothingIsChargedOrBoughtWithAFullInventory) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(10000);
    Inventory inventory(1);

    auto result = market.buy(NpcType::PIERRE, "pumpkin", 51, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::INVENTORY_FULL);
    EXPECT_EQ(wallet.get_amount(), 10000u);
    EXPECT_EQ(inventory.list_items()[0].amount, 0);
}

TEST(MarketBuy, AnUnknownProductIsRejected) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto result = market.buy(NpcType::PIERRE, "espada_magica", 1, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::UNKNOWN_PRODUCT);
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketBuy, AMerchantThatDoesNotSellTheProductRejectsIt) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto result = market.buy(NpcType::CLINT, "pumpkin", 1, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::NOT_OFFERED);
    EXPECT_EQ(wallet.get_amount(), 100u);
    EXPECT_EQ(inventory.list_items()[0].amount, 0);
}

TEST(MarketBuy, WithExactlyEnoughMoneyItIsBought) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(40);
    Inventory inventory;

    auto result = market.buy(NpcType::PIERRE, "pumpkin", 2, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::OK);
    EXPECT_EQ(wallet.get_amount(), 0u);
}


/*******/


TEST(MarketSell, SellingACropPaysItsPriceAndRemovesItFromTheInventory) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 3);

    auto result = market.sell(NpcType::PIERRE, "pumpkin", 2, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::OK);
    EXPECT_EQ(wallet.get_amount(), 100u);
    EXPECT_EQ(inventory.list_items()[0].amount, 1);
}

TEST(MarketSell, SellingMoreThanOwnedSellsNothing) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 1);

    auto result = market.sell(NpcType::PIERRE, "pumpkin", 2, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::NOT_ENOUGH_ITEMS);
    EXPECT_EQ(wallet.get_amount(), 0u);
    EXPECT_EQ(inventory.list_items()[0].amount, 1);
}

TEST(MarketSell, TheLowestQualitiesAreSoldFirst) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Perfect), 2);
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 2);

    auto result = market.sell(NpcType::PIERRE, "pumpkin", 3, wallet, inventory);

    // 2 base (50 cada una) + 1 perfecta (400)
    EXPECT_EQ(result, TransactionResult::OK);
    EXPECT_EQ(wallet.get_amount(), 500u);
    auto items = inventory.list_items();
    EXPECT_EQ(items[0].info.quality, static_cast<uint8_t>(Quality::Perfect));
    EXPECT_EQ(items[0].amount, 1);  // queda una perfecta
    EXPECT_EQ(items[1].amount, 0);  // las base se vendieron todas
}

TEST(MarketSell, ABigSaleIsPaidItsValue) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Perfect), 200);

    auto result = market.sell(NpcType::PIERRE, "pumpkin", 200, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::OK);
    EXPECT_EQ(wallet.get_amount(), 80000u);  // 200 * 400
}

TEST(MarketSell, AnUnknownProductIsRejected) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;

    auto result = market.sell(NpcType::PIERRE, "espada_magica", 1, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::UNKNOWN_PRODUCT);
}

TEST(MarketSell, AMerchantThatDoesNotBuyTheProductRejectsIt) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 3);

    auto result = market.sell(NpcType::CLINT, "pumpkin", 2, wallet, inventory);  // Clint solo compra minerales

    EXPECT_EQ(result, TransactionResult::NOT_OFFERED);
    EXPECT_EQ(wallet.get_amount(), 0u);
    EXPECT_EQ(inventory.list_items()[0].amount, 3);
}

TEST(MarketSell, ToolsCannotBeSold) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;

    auto result = market.sell(NpcType::PIERRE, "pickaxe", 1, wallet, inventory);

    EXPECT_EQ(result, TransactionResult::UNKNOWN_PRODUCT);
    EXPECT_EQ(wallet.get_amount(), 0u);
}

// TEST(MarketSell, ClintBuysOres) {
//     Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
//     Wallet wallet(0);
//     Inventory inventory;
//     // el item de mineral se crea con la clase correspondiente cuando exista; si todavía no
//     // existe, este test se agrega apenas esté disponible
// }
