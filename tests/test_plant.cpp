#include <gtest/gtest.h>

#include "server/game/plant.h"
#include "common/constants.h"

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


/***********/


TEST(PlantWatering, CropWithoutWateringNeverNeedsWater) {
    Crop no_water_crop{0, 7, 50};   // planta que necesita 0 riegos por dia
    Plant plant(no_water_crop);
    EXPECT_FALSE(plant.needs_water(500));
    EXPECT_FALSE(plant.water(500));
}

TEST(PlantWatering, JustPlantedPumpkinNeedsWater) {
    int now = 0;
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.needs_water(now));
}

TEST(PlantWatering, DayPlantedNeedsWater) {
    int now = 500; // mismo dia que se planto, ~8 horas
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.needs_water(now));
}

TEST(PlantWatering, SecondDayNeedsWater) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    plant.advance_day();
    EXPECT_TRUE(plant.needs_water(DAY_LENGTH_MINUTES));  // despues de un dia
}

TEST(PlantWatering, DoesntNeedWaterBeforeDayStarts) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    plant.advance_day();
    EXPECT_FALSE(plant.needs_water(DAY_LENGTH_MINUTES-1));
}

TEST(PlantWatering, DayStartAccumulatesOverDays) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);

    for (int i = 0; i < 3; i++) {
        plant.advance_day();
    }

    // el día 4 empieza recién en el minuto 3*DAY_LENGTH_MINUTES = day_start
    EXPECT_FALSE(plant.needs_water(3 * DAY_LENGTH_MINUTES - 1));
    EXPECT_TRUE(plant.needs_water(3 * DAY_LENGTH_MINUTES));
}

TEST(PlantWatering, DoesntNeedWaterAfterWatering) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(500));
    EXPECT_FALSE(plant.needs_water(500));
}

TEST(PlantWatering, CantWaterTwice) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(500));
    EXPECT_FALSE(plant.water(500));
}

TEST(PlantWatering, CanWaterAfterOneDay) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(0));
    plant.advance_day();
    EXPECT_TRUE(plant.water(DAY_LENGTH_MINUTES));
}

TEST(PlantWatering, StrawberryNeedsSecondWateringWhenSecondWindowOpens) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    EXPECT_TRUE(plant.water(0));
    EXPECT_FALSE(plant.needs_water(599)); //todavia no abrio la ventana
    EXPECT_TRUE(plant.needs_water(600));  
    EXPECT_TRUE(plant.water(600));
    EXPECT_FALSE(plant.needs_water(1199)); //este dia ya no necesita riegos
}
