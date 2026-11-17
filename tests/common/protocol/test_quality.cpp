#include <gtest/gtest.h>

#include "../../../common/protocol/inventory/quality.h"
#include "../../../server/game/plant/quality_rules.h"


TEST(QualityOrder, LevelsAreOrderedFromLowestToHighest) {
    EXPECT_LT(Quality::Base, Quality::Good);
    EXPECT_LT(Quality::Good, Quality::Excellent);
    EXPECT_LT(Quality::Excellent, Quality::Incredible);
    EXPECT_LT(Quality::Incredible, Quality::Perfect);
}

TEST(QualityOrder, IncredibleOrBetterCanBeCheckedWithOneComparison) {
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


/*****/


TEST(QualityFromScore, ZeroScoreIsBase) {
    EXPECT_EQ(quality_from_score(0.0), Quality::Base);
}

TEST(QualityFromScore, FullScoreIsPerfect) {
    EXPECT_EQ(quality_from_score(1.0), Quality::Perfect);
}

TEST(QualityFromScore, ExactMultiplierValuesReachTheirLevel) {
    QualityRules rules;
    rules.level_tolerance = 1.0;   // sin tolerancia, el umbral es el multiplicador exacto

    EXPECT_EQ(quality_from_score(1.25 / 8, rules), Quality::Good);
    EXPECT_EQ(quality_from_score(2.0 / 8, rules), Quality::Excellent);
    EXPECT_EQ(quality_from_score(4.0 / 8, rules), Quality::Incredible);
    EXPECT_EQ(quality_from_score(1.0, rules), Quality::Perfect);
}

TEST(QualityFromScore, JustBelowEachMultiplierFallsToTheLowerLevel) {
    EXPECT_EQ(quality_from_score(0.13), Quality::Base); // no llega a good
    EXPECT_EQ(quality_from_score(0.22), Quality::Good); // no llega a excellent
    EXPECT_EQ(quality_from_score(0.44), Quality::Excellent); // no llega a incredible
    EXPECT_EQ(quality_from_score(0.89), Quality::Incredible); // no llega a perfect
}
TEST(QualityFromScore, DefaultToleranceMakesPerfectReachable) {
    // implementar
}

TEST(QualityFromScore, HigherScoreNeverGivesLowerQuality){
    // implementar
}

TEST(QualityFromScore, WeightsSumToOne){
    // implementar
}
