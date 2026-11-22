#include <gtest/gtest.h>

#include "../../../../../server/game/entity/player/vitals.h"

TEST(VitalsEnergy, EnergyStartsFull) {
    Vitals vitals(100, 100);
    EXPECT_EQ(vitals.get_energy(), 100);
}

TEST(VitalsEnergy, SpendingEnergyLowersIt) {
    Vitals vitals(100, 100);
    vitals.spend_energy(30);
    EXPECT_EQ(vitals.get_energy(), 70);
}

TEST(VitalsEnergy, EnergyNeverGoesBelowZero) {
    Vitals vitals(100, 100);
    vitals.spend_energy(150);
    EXPECT_EQ(vitals.get_energy(), 0);
}

TEST(VitalsEnergy, ZeroEnergyMeansUnconscious) {
    Vitals vitals(100, 100);
    EXPECT_FALSE(vitals.is_unconscious());
    vitals.spend_energy(100);
    EXPECT_TRUE(vitals.is_unconscious());
}

TEST(VitalsEnergy, FullEnergyKeepsNormalSpeed) {
    Vitals vitals(100, 100);
    EXPECT_DOUBLE_EQ(vitals.speed_multiplier(), 1.0);
}

TEST(VitalsEnergy, TenPercentOrLessHalvesTheSpeed) {
    Vitals vitals(100, 100);
    vitals.spend_energy(90);
    EXPECT_DOUBLE_EQ(vitals.speed_multiplier(), 0.5);
}

TEST(VitalsEnergy, JustAboveTenPercentKeepsNormalSpeed) {
    Vitals vitals(100, 100);
    vitals.spend_energy(89);
    EXPECT_DOUBLE_EQ(vitals.speed_multiplier(), 1.0);
}

TEST(VitalsEnergy, TheTenPercentIsRelativeToTheMaximum) {
    Vitals vitals(100, 200);
    vitals.spend_energy(180);
    EXPECT_DOUBLE_EQ(vitals.speed_multiplier(), 0.5);
}


/*******/


TEST(VitalsLife, LifeStartsFull) {
    Vitals vitals(100, 100);
    EXPECT_EQ(vitals.get_life(), 100);
}

TEST(VitalsLife, TakingDamageLowersLife) {
    Vitals vitals(100, 100);
    vitals.take_damage(50);
    EXPECT_EQ(vitals.get_life(), 50);
}

TEST(VitalsLife, LifeNeverGoesBelowZero) {
    Vitals vitals(100, 100);
    vitals.take_damage(150);
    EXPECT_EQ(vitals.get_life(), 0);
}

TEST(VitalsLife, ZeroLifeMeansUnconscious) {
    Vitals vitals(100, 100);
    vitals.take_damage(150);
    EXPECT_TRUE(vitals.is_unconscious());
}

TEST(VitalsLife, FullLifeKeepsNormalAttack) {
    Vitals vitals(100, 100);
    EXPECT_DOUBLE_EQ(vitals.attack_multiplier(), 1.0);
}

TEST(VitalsLife, TwentyPercentOrLessHalvesAttack) {
    Vitals vitals(100, 100);
    vitals.take_damage(80);
    EXPECT_DOUBLE_EQ(vitals.attack_multiplier(), 0.5);
}

TEST(VitalsLife, JustAboveTwentyPercentKeepsNormalAttack) {
    Vitals vitals(100, 100);
    vitals.take_damage(79);
    EXPECT_DOUBLE_EQ(vitals.attack_multiplier(), 1.0);
}

TEST(VitalsLife, TheTwentyPercentIsRelativeToTheMaximum) {
    Vitals vitals(200, 100);
    vitals.take_damage(160);
    EXPECT_DOUBLE_EQ(vitals.attack_multiplier(), 0.5);
}


/*******/


TEST(VitalsWakeUp, SleepingOnBedRestoresLifeAndEnergy) {
    Vitals vitals(100, 100);
    vitals.take_damage(20);
    vitals.spend_energy(20);
    vitals.wake_up(true);
    EXPECT_EQ(vitals.get_energy(), 100);
    EXPECT_EQ(vitals.get_life(), 100);
}

TEST(VitalsWakeUp, NotSleepingInBedRestoresHalf) {
    Vitals vitals(100, 100);
    vitals.take_damage(100);
    vitals.spend_energy(100);
    vitals.wake_up(false);
    EXPECT_EQ(vitals.get_life(), 50);
    EXPECT_EQ(vitals.get_energy(), 50);
}

TEST(VitalsWakeUp, AfterWakingUpThePlayerIsNotUnconscious) {
    Vitals vitals(100, 100);
    vitals.take_damage(100);
    vitals.spend_energy(100);
    ASSERT_TRUE(vitals.is_unconscious());
    vitals.wake_up(false);
    EXPECT_FALSE(vitals.is_unconscious());
}

TEST(VitalsWakeUp, HalfOfAnOddMaximumRoundsDown) {
    Vitals vitals(101, 101);
    vitals.take_damage(101);
    vitals.spend_energy(101);
    vitals.wake_up(false);
    EXPECT_EQ(vitals.get_life(), 50);
    EXPECT_EQ(vitals.get_energy(), 50);
}


/*******/


TEST(VitalsCheats, SettingEnergyChangesIt) {
    Vitals vitals(100, 100);
    vitals.set_energy(40);
    EXPECT_EQ(vitals.get_energy(), 40);
}

TEST(VitalsCheats, SettingEnergyAboveTheMaximumSetsLifeToMaximum) {
    Vitals vitals(100, 100);
    vitals.set_energy(500);
    EXPECT_EQ(vitals.get_energy(), 100);
}

TEST(VitalsCheats, SettingEnergyBelowOrEqualToZeroSetsEnergyToZero) {
    Vitals vitals(100, 100);
    vitals.set_energy(0);
    EXPECT_EQ(vitals.get_energy(), 0);
}

TEST(VitalsCheats, SettingLifeChangesIt) {
    Vitals vitals(100, 100);
    vitals.set_life(40);
    EXPECT_EQ(vitals.get_life(), 40);
}

TEST(VitalsCheats, SettingLifeAboveTheMaximumSetsLifeToMaximum) {
    Vitals vitals(100, 100);
    vitals.set_life(500);
    EXPECT_EQ(vitals.get_life(), 100);
}

TEST(VitalsCheats, SettingLifeBelowOrEqualToZeroSetsLifeToZero) {
    Vitals vitals(100, 100);
    vitals.set_life(0);
    EXPECT_EQ(vitals.get_life(), 0);
}
