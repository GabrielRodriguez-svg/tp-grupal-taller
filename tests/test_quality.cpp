#include <gtest/gtest.h>

#include "common/quality.h"


TEST(QualityOrder, LevelsAreOrderedFromLowestToHighest) {
    EXPECT_LT(Quality::Base, Quality::Good);
    EXPECT_LT(Quality::Good, Quality::Excellent);
    EXPECT_LT(Quality::Excellent, Quality::Incredible);
    EXPECT_LT(Quality::Incredible, Quality::Perfect);
}

TEST(QualityOrder, IncredibleOrBetterCanBeCheckedWithOneComparison) {
    EXPECT_TRUE(Quality::Incredible >= Quality::Incredible);
    EXPECT_TRUE(Quality::Perfect >= Quality::Incredible);
    EXPECT_FALSE(Quality::Excellent >= Quality::Incredible);
    EXPECT_FALSE(Quality::Base >= Quality::Incredible);
}

TEST(QualityOrder, HigherQualityHasHigherMultiplier) {
    EXPECT_LT(quality_multiplier(Quality::Base), quality_multiplier(Quality::Good));
    EXPECT_LT(quality_multiplier(Quality::Good), quality_multiplier(Quality::Excellent));
    EXPECT_LT(quality_multiplier(Quality::Excellent), quality_multiplier(Quality::Incredible));
    EXPECT_LT(quality_multiplier(Quality::Incredible), quality_multiplier(Quality::Perfect));
}