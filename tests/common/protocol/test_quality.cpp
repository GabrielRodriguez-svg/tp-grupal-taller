#include <set>

#include <gtest/gtest.h>

#include "../../../common/protocol/inventory/quality.h"
#include "../../../server/game/plant/quality_rules.h"
#include "../../../server/game/random_generator.h"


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


TEST(QualityFromScore, ZeroScoreIsBase) { EXPECT_EQ(quality_from_score(0.0), Quality::Base); }

TEST(QualityFromScore, FullScoreIsPerfect) { EXPECT_EQ(quality_from_score(1.0), Quality::Perfect); }

TEST(QualityFromScore, ExactMultiplierValuesReachTheirLevel) {
    QualityRules rules;
    rules.level_tolerance = 1.0;  // sin tolerancia, el umbral es el multiplicador exacto

    EXPECT_EQ(quality_from_score(1.25 / 8, rules), Quality::Good);
    EXPECT_EQ(quality_from_score(2.0 / 8, rules), Quality::Excellent);
    EXPECT_EQ(quality_from_score(4.0 / 8, rules), Quality::Incredible);
    EXPECT_EQ(quality_from_score(1.0, rules), Quality::Perfect);
}

TEST(QualityFromScore, JustBelowEachMultiplierFallsToTheLowerLevel) {
    EXPECT_EQ(quality_from_score(0.13), Quality::Base);        // no llega a good
    EXPECT_EQ(quality_from_score(0.22), Quality::Good);        // no llega a excellent
    EXPECT_EQ(quality_from_score(0.44), Quality::Excellent);   // no llega a incredible
    EXPECT_EQ(quality_from_score(0.89), Quality::Incredible);  // no llega a perfect
}
TEST(QualityFromScore, DefaultToleranceMakesPerfectReachable) {
    EXPECT_EQ(quality_from_score(0.95),
              Quality::Perfect);  // sobre el umbral level_tolerance logra el perfecto
    EXPECT_EQ(quality_from_score(0.85),
              Quality::Incredible);  // debajo del umbral queda en incredible
}

TEST(QualityFromScore, DefaultToleranceLetsEachLevelBeReachedEarly) {
    // si llega al 90% entonces le da ese nivel
    EXPECT_EQ(quality_from_score(0.15), Quality::Good);
    EXPECT_EQ(quality_from_score(0.24), Quality::Excellent);
    EXPECT_EQ(quality_from_score(0.49), Quality::Incredible);
}


/*****/


TEST(HarvestFactor, HarvestingTheSameDayIsFullFactor) { EXPECT_DOUBLE_EQ(harvest_factor(0), 1.0); }

TEST(HarvestFactor, HarvestingOneDayLateIsTwoOutOfThree) {
    double factor = 2.0 / 3.0;
    EXPECT_DOUBLE_EQ(harvest_factor(1), factor);
}

TEST(HarvestFactor, HarvestingTwoDaysLateIsOneOutOfThree) {
    EXPECT_DOUBLE_EQ(harvest_factor(2), 1.0 / 3.0);
}

TEST(HarvestFactor, HarvestingThreeDaysLateIsNullFactor) {
    EXPECT_DOUBLE_EQ(harvest_factor(3), 0.0);
}

TEST(HarvestFactor, HarvestingTenDaysLateIsNullFactor) {
    EXPECT_DOUBLE_EQ(harvest_factor(10), 0.0);
}

TEST(HarvestFactor, TheGraceDaysComeFromTheRules) {
    QualityRules rules;
    rules.harvest_grace_days = 5;

    double factor = 4.0 / 5.0;

    EXPECT_DOUBLE_EQ(harvest_factor(5, rules), 0.0);
    EXPECT_DOUBLE_EQ(harvest_factor(1, rules), factor);
}

TEST(HarvestFactor, WithZeroGraceDaysOnlyTheSameDayIsFullFactor) {
    QualityRules rules;
    rules.harvest_grace_days = 0;

    EXPECT_DOUBLE_EQ(harvest_factor(0, rules), 1.0);
    EXPECT_DOUBLE_EQ(harvest_factor(1, rules), 0.0);
}


/*******/


TEST(QualityScore, AllFactorsAtOneIsFullScore) {
    EXPECT_DOUBLE_EQ(quality_score(1.0, 1.0, 1.0), 1.0);
}

TEST(QualityScore, AllFactorsAtZeroIsNullScore) {
    EXPECT_DOUBLE_EQ(quality_score(0.0, 0.0, 0.0), 0.0);
}

TEST(QualityScore, EachFactorHasItsWeight) {
    EXPECT_DOUBLE_EQ(quality_score(1.0, 0.0, 0.0), 0.45);
    EXPECT_DOUBLE_EQ(quality_score(0.0, 1.0, 0.0), 0.45);
    EXPECT_DOUBLE_EQ(quality_score(0.0, 0.0, 1.0), 0.10);
}

TEST(QualityScore, UsesTheWeightsFromTheRules) {
    QualityRules rules;
    rules.water_weight = 0.5;
    rules.harvest_weight = 0.3;
    rules.luck_weight = 0.2;

    // 0.5 * 1.0 + 0.3 * 0.6 + 0.2 * 0.2  =  0.5 + 0.18 + 0.04  =  0,72
    EXPECT_DOUBLE_EQ(quality_score(1.0, 0.6, 0.2, rules), 0.72);
}

TEST(QualityScore, DefaultWeightsSumToOne) {
    QualityRules rules;

    EXPECT_DOUBLE_EQ(rules.water_weight + rules.harvest_weight + rules.luck_weight, 1.0);
}

TEST(QualityScore, TheScoreNeverExceedsOne) {
    EXPECT_DOUBLE_EQ(quality_score(1.0, 1.0, 100.0), 1.0);
}

TEST(QualityScore, TheScoreNeverGoesBelowZero) {
    EXPECT_DOUBLE_EQ(quality_score(-1.0, -1.0, -1.0), 0.0);
}


/*********/


TEST(RollLuck, TheLuckIsBetweenZeroAndOne) {
    RandomGenerator generator(42);

    for (int i = 0; i < 1000; i++) {
        double luck = roll_luck(generator);
        EXPECT_GE(luck, 0.0);  // GE es greater or equal
        EXPECT_LE(luck, 1.0);  // y LE lower or equal
    }
}

TEST(RollLuck, TheLuckIsNotAlwaysTheSame) {
    RandomGenerator generator(42);
    std::set<double> values;

    for (int i = 0; i < 100; i++) {
        values.insert(roll_luck(generator));
    }

    EXPECT_GT(values.size(), 1u);
}
