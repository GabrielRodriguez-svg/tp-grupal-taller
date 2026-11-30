#include <gtest/gtest.h>

#include "../../../common/constants.h"
#include "../../../server/game/plant/crop_data.h"
#include "../../../server/game/plant/plant.h"
#include "common/protocol/inventory/crop_type.h"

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

}  // namespace

TEST(CropTable, StrawberryMatchesSpec) {
    CropData strawberry = crop_data(CropType::STRAWBERRY);
    EXPECT_EQ(strawberry.water_per_day, 2);
    EXPECT_EQ(strawberry.days_to_harvest, 4);
    EXPECT_EQ(strawberry.base_price, 25);
}

TEST(CropTable, OnionMatchesSpec) {
    CropData onion = crop_data(CropType::GREEN_ONION);
    EXPECT_EQ(onion.water_per_day, 3);
    EXPECT_EQ(onion.days_to_harvest, 2);
    EXPECT_EQ(onion.base_price, 12);
}

TEST(CropTable, PotatoMatchesSpec) {
    CropData potato = crop_data(CropType::POTATO);
    EXPECT_EQ(potato.water_per_day, 2);
    EXPECT_EQ(potato.days_to_harvest, 3);
    EXPECT_EQ(potato.base_price, 18);
}

TEST(CropTable, PumpkinMatchesSpec) {
    CropData pumpkin = crop_data(CropType::PUMPKIN);
    EXPECT_EQ(pumpkin.water_per_day, 1);
    EXPECT_EQ(pumpkin.days_to_harvest, 7);
    EXPECT_EQ(pumpkin.base_price, 50);
}


/***********/


TEST(CropCycle, PumpkinWateredForSevenDaysIsReady) {
    CropData pumpkin = crop_data(CropType::PUMPKIN);
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(CropCycle, PumpkinWateredForSixDaysIsNotReady) {
    CropData pumpkin = crop_data(CropType::PUMPKIN);
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(CropCycle, OnionWateredForTwoDaysIsReady) {
    CropData onion = crop_data(CropType::GREEN_ONION);
    Plant plant(onion, CropType::GREEN_ONION);
    for (int day = 0; day < 2; day++) {
        water_and_advance(plant, day, onion.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(CropCycle, OnionWateredForOneDayIsNotReady) {
    CropData onion = crop_data(CropType::GREEN_ONION);
    Plant plant(onion, CropType::GREEN_ONION);
    water_and_advance(plant, 0, onion.water_per_day);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(CropCycle, OnionWateredTwiceADayNeverGrowsAndLosesOnePerDay) {
    CropData onion = crop_data(CropType::GREEN_ONION);  // cebolla -> ventanas de 400 minutos
    Plant plant(onion, CropType::GREEN_ONION);
    for (int day = 0; day < 5; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES + 400));
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
    EXPECT_EQ(plant.get_lost_water(), 5);
}
