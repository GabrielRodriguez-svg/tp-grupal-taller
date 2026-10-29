#include <gtest/gtest.h>

#include "server/game/plant.h"

TEST(PlantGrowth, NewPlantIsNotReady) {
    Crop pumpkin{1, 7, 50};   // riegos por día, días hasta la cosecha, precio
    Plant plant(pumpkin);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SixDaysNotReady) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    for (int i=0; i<6; i++){
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SevenDaysReady) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    for (int i=0; i<7; i++){
        plant.advance_day();
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, EightDaysStillReady) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    for (int i=0; i<8; i++){
        plant.advance_day();
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}
