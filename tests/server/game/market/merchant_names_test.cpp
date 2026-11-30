#include "../../../../server/game/market/merchant_names.h"

#include <gtest/gtest.h>

TEST(MerchantNames, EachMerchantIsFoundByItsName) {
    auto pierre = merchant_from_name("pierre");
    auto clint = merchant_from_name("clint");
    auto marnie = merchant_from_name("marnie");
    auto robin = merchant_from_name("robin");

    ASSERT_TRUE(pierre.has_value());
    ASSERT_TRUE(clint.has_value());
    ASSERT_TRUE(marnie.has_value());
    ASSERT_TRUE(robin.has_value());
    EXPECT_EQ(pierre.value(), NpcType::PIERRE);
    EXPECT_EQ(clint.value(), NpcType::CLINT);
    EXPECT_EQ(marnie.value(), NpcType::MARNIE);
    EXPECT_EQ(robin.value(), NpcType::ROBIN);
}

TEST(MerchantNames, AnUnknownNameIsNotAMerchant) {
    EXPECT_FALSE(merchant_from_name("gabriel").has_value());
    EXPECT_FALSE(merchant_from_name("").has_value());
}

TEST(MerchantNames, NamesAreMatchedWithoutCaseSensitivity) {
    EXPECT_EQ(merchant_from_name("Pierre"), NpcType::PIERRE);
    EXPECT_EQ(merchant_from_name("CLINT"), NpcType::CLINT);
}
