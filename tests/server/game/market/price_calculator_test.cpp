#include "../../../../server/game/market/price_calculator.h"

#include <gtest/gtest.h>

TEST(SalePrice, BaseQualityPaysTheBasePrice) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};  // base, good, excellent, incredible, perfect

    EXPECT_EQ(sale_price(50, Quality::Base, config), 50);
}

TEST(SalePrice, GoodQualityMultipliesTheBasePrice) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(100, Quality::Good, config), 125);
}

TEST(SalePrice, ExcellentQualityDoublesThePrice) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(50, Quality::Excellent, config), 100);
}

TEST(SalePrice, IncredibleQualityQuadruplesThePrice) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(50, Quality::Incredible, config), 200);
}

TEST(SalePrice, PerfectQualityMultipliesThePriceByEight) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(50, Quality::Perfect, config), 400);
}

TEST(SalePrice, TheMultipliersComeFromTheConfiguration) {
    QualityConfig config{1.0, 1.5, 3.0, 5.0, 10.0};  // valores distintos

    EXPECT_EQ(sale_price(100, Quality::Good, config), 150);
    EXPECT_EQ(sale_price(100, Quality::Perfect, config), 1000);
}

TEST(SalePrice, ThePriceIsRounded) {
    QualityConfig config{1.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(18, Quality::Good, config), 23);  // 22,5 redondea para arriba
    EXPECT_EQ(sale_price(25, Quality::Good, config), 31);  // 31,25 redondea para abajo
}

TEST(SalePrice, TheBaseMultiplierAlsoComesFromTheConfiguration) {
    QualityConfig config{2.0, 1.25, 2.0, 4.0, 8.0};

    EXPECT_EQ(sale_price(50, Quality::Base, config), 100);
}
