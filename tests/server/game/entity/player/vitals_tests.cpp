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
    EXPECT_TRUE(vitals.get_energy() == 100);
    EXPECT_TRUE(vitals.get_life() == 100);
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




/*

Despertar

[ ] wake_up(true) (durmió en la cama): vida y energía al máximo
[ ] wake_up(false) (no llegó a la cama, o cayó inconsciente): la mitad del máximo
[ ] Después de despertar ya no está inconsciente
[ ] Máximo impar: decidí cómo redondear la mitad y dejalo en un test


Para los cheats (el enunciado pide poder fijar vida y energía a un valor)

[ ] set_energy(n) y set_health(n), que respetan el rango entre 0 y el máximo

*/