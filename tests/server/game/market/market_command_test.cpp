#include <gtest/gtest.h>

#include "../../../../server/game/market/market_command.h"

TEST(MarketCommandParser, ConsultCatalogIsRecognized) {
    auto command = parse_market_command("/consultar_catalogo");

    EXPECT_EQ(command.kind, MarketCommandKind::CONSULT_CATALOG);
}

TEST(MarketCommandParser, BuyHasTheProductAndTheAmount) {
    auto command = parse_market_command("/comprar pumpkin 2");

    EXPECT_EQ(command.kind, MarketCommandKind::BUY);
    EXPECT_EQ(command.product, "pumpkin");
    EXPECT_EQ(command.amount, 2u);
}

TEST(MarketCommandParser, SellHasTheProductAndTheAmount) {
    auto command = parse_market_command("/vender gold 5");

    EXPECT_EQ(command.kind, MarketCommandKind::SELL);
    EXPECT_EQ(command.product, "gold");
    EXPECT_EQ(command.amount, 5u);
}

TEST(MarketCommandParser, WithoutAmountItIsOne) {
    auto command = parse_market_command("/comprar pumpkin");

    EXPECT_EQ(command.kind, MarketCommandKind::BUY);
    EXPECT_EQ(command.product, "pumpkin");
    EXPECT_EQ(command.amount, 1u);
}

TEST(MarketCommandParser, AnAmountThatIsNotANumberIsInvalid) {
    auto command = parse_market_command("/comprar pumpkin abc");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, AnAmountOfZeroIsInvalid) {
    auto command = parse_market_command("/comprar pumpkin 0");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, ANegativeAmountIsInvalid) {
    auto command = parse_market_command("/vender gold -3");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, BuyWithoutProductIsInvalid) {
    auto command = parse_market_command("/comprar");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, AnAmountTooBigToStoreIsInvalid) {
    auto command = parse_market_command("/comprar pumpkin 99999999999999999999");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, AnUnknownCommandIsInvalid) {
    auto command = parse_market_command("/regalar pumpkin 2");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, TextWithoutSlashIsInvalid) {
    auto command = parse_market_command("comprar pumpkin 2");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

TEST(MarketCommandParser, ExtraSpacesAreTolerated) {
    auto command = parse_market_command("  /vender    gold    5  ");

    EXPECT_EQ(command.kind, MarketCommandKind::SELL);
    EXPECT_EQ(command.product, "gold");
    EXPECT_EQ(command.amount, 5u);
}

TEST(MarketCommandParser, ExtraWordsAfterTheAmountAreInvalid) {
    auto command = parse_market_command("/comprar pumpkin 2 pumpkin");

    EXPECT_EQ(command.kind, MarketCommandKind::INVALID);
}

