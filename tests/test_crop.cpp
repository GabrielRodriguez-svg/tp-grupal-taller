#include <gtest/gtest.h>

#include "common/constants.h"
#include "server/game/crop.h"
#include "server/game/plant.h"

namespace {

// hace todos los riegos necesarios del día
void water_day(Plant& plant, int day, int waterings_per_day) {
    int window_length = DAY_LENGTH_MINUTES / waterings_per_day;
    for (int i = 0; i < waterings_per_day; i++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES + i * window_length));
    }
}

// hace todos los riegos necesarios del día y avanza de día
void water_and_advance(Plant& plant, int day, int waterings_per_day) {
    water_day(plant, day, waterings_per_day);
    plant.advance_day();
}

}

TEST(CropData, StrawberryMatchesSpec) {
    Crop strawberry = crop_data(CropType::Strawberry);
    EXPECT_EQ(strawberry.water_per_day, 2);
    EXPECT_EQ(strawberry.days_to_harvest, 4);
    EXPECT_EQ(strawberry.base_price, 25);
}

TEST(CropData, OnionMatchesSpec) {
    Crop onion = crop_data(CropType::Onion);
    EXPECT_EQ(onion.water_per_day, 3);
    EXPECT_EQ(onion.days_to_harvest, 2);
    EXPECT_EQ(onion.base_price, 12);
}

TEST(CropData, PotatoMatchesSpec) {
    Crop potato = crop_data(CropType::Potato);
    EXPECT_EQ(potato.water_per_day, 2);
    EXPECT_EQ(potato.days_to_harvest, 3);
    EXPECT_EQ(potato.base_price, 18);
}

TEST(CropData, PumpkinMatchesSpec) {
    Crop pumpkin = crop_data(CropType::Pumpkin);
    EXPECT_EQ(pumpkin.water_per_day, 1);
    EXPECT_EQ(pumpkin.days_to_harvest, 7);
    EXPECT_EQ(pumpkin.base_price, 50);
}


/***********/


TEST(CropCycle, PumpkinWateredForSevenDaysIsReady) {
    Crop pumpkin = crop_data(CropType::Pumpkin);
    Plant plant(pumpkin);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(CropCycle, PumpkinWateredForSixDaysIsNotReady) {
    Crop pumpkin = crop_data(CropType::Pumpkin);
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(CropCycle, OnionWateredForTwoDaysIsReady) {
    Crop onion = crop_data(CropType::Onion);
    Plant plant(onion);
    for (int day = 0; day < 2; day++) {
        water_and_advance(plant, day, onion.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(CropCycle, OnionWateredForOneDayIsNotReady) {
    Crop onion = crop_data(CropType::Onion);
    Plant plant(onion);
    water_and_advance(plant, 0, onion.water_per_day);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(CropCycle, OnionWateredTwiceADayNeverGrowsAndLosesOnePerDay) {
    Crop onion = crop_data(CropType::Onion);    // cebolla -> ventanas de 400 minutos
    Plant plant(onion);
    for (int day = 0; day < 5; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES + 400));
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 5);
}
