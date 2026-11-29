#include <gtest/gtest.h>

#include "../../../../server/game/market/market_chat.h"
#include "../../../../common/loader/quality_config.h"
#include "../../../../server/game/inventory/item/crop/crop.h"

#include "market_test_helpers.h"

TEST(MarketChat, BuyingSeedsTellsThePlayerWhatHeBoughtAndPaid) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/comprar pumpkin 2", wallet,
                                     inventory);

    EXPECT_EQ(answer, "Compraste 2 pumpkin por 40.");
    EXPECT_EQ(wallet.get_amount(), 60u);
}

TEST(MarketChat, WithoutEnoughMoneyThePlayerIsToldSo) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(10);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/comprar pumpkin 2", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No te alcanza para comprar este producto.");
    EXPECT_EQ(wallet.get_amount(), 10u);
}

TEST(MarketChat, AnUnknownProductIsReportedWhenBuying) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/comprar espada 1", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No conozco ese producto.");
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketChat, AMerchantTellsPlayerIfTheyDontSellAProduct) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/comprar lamp 1", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No vendo ese producto.");
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketChat, WithAFullInventoryTheMerchantRefusesToSell) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(10000);
    Inventory inventory(1);

    auto answer = run_market_command(market, NpcType::PIERRE, "/comprar pumpkin 51", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No tenés lugar en el inventario.");
    EXPECT_EQ(wallet.get_amount(), 10000u);
}

TEST(MarketChat, AStrangeCommandIsNotUnderstood) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "hola, como andas", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No entendí lo que pediste.");
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketChat, SellingACropTellsThePlayerWhatHeSoldAndEarned) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 3);

    auto answer = run_market_command(market, NpcType::PIERRE, "/vender pumpkin 2", wallet,
                                     inventory);

    EXPECT_EQ(answer, "Vendiste 2 pumpkin por 100.");
    EXPECT_EQ(wallet.get_amount(), 100u);
}

TEST(MarketChat, SellingMoreThanOwnedIsRefused) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 1);

    auto answer = run_market_command(market, NpcType::PIERRE, "/vender pumpkin 2", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No tenés tantos para vender.");
    EXPECT_EQ(wallet.get_amount(), 0u);
}

TEST(MarketChat, AMerchantThatDoesNotBuyTheProductSaysSo) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;
    inventory.add_item(std::make_unique<Crop>(CropType::PUMPKIN, Quality::Base), 1);

    // Clint no compar cultivos
    auto answer = run_market_command(market, NpcType::CLINT, "/vender pumpkin 1", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No compro ese producto.");
    EXPECT_EQ(wallet.get_amount(), 0u);
}

TEST(MarketChat, AnUnknownProductIsReportedWhenSelling) {
    Market market(test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(0);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/vender espada 1", wallet,
                                     inventory);

    EXPECT_EQ(answer, "No conozco ese producto.");
    EXPECT_EQ(wallet.get_amount(), 0u);
}

TEST(MarketChat, ConsultingTheCatalogListsWhatTheMerchantTrades) {
    Market market(full_test_prices(), QualityConfig{1.0, 1.25, 2.0, 4.0, 8.0});
    Wallet wallet(100);
    Inventory inventory;

    auto answer = run_market_command(market, NpcType::PIERRE, "/consultar_catalogo", wallet,
                                     inventory);

    EXPECT_EQ(answer,
              "Pierre vende: green_onion 10, potato 15, pumpkin 20, strawberry 12. "
              "Pierre compra: green_onion 25, potato 40, pumpkin 50, strawberry 30.");
    EXPECT_EQ(wallet.get_amount(), 100u);
}
