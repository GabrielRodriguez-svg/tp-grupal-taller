#include <gtest/gtest.h>
#include <set>

#include "server/game/plant.h"
#include "common/constants.h"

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

TEST(PlantGrowth, NewPlantIsNotReady) {
    Crop pumpkin{1, 7, 50};   // riegos por día, días hasta la cosecha, precio
    Plant plant(pumpkin);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SixWateredDaysNotReady) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SevenWateredDaysReady) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, EightWateredDaysStillReady) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 8; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, NeverWateredPlantNeverGrows) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 10; day++) {
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SkippedDayDelaysHarvest) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 7; day++) {
        if (day == 3) {
            plant.advance_day();    // día sin riego => no crece
        } else {
            water_and_advance(plant, day, pumpkin.water_per_day);
        }
    }
    EXPECT_FALSE(plant.ready_to_harvest());   // pasaron 7 dias, crecio 6  =>  esperamos falso

    water_and_advance(plant, 7, pumpkin.water_per_day);
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, StrawberryWateredOnceADayDoesNotGrow) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    for (int day = 0; day < 10; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));   // solo el primer riego
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, StrawberryFullyWateredGrows) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    for (int day = 0; day < 4; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);  // la regamos los días que son necesarios
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, CropWithoutWateringGrowsOnItsOwn) {
    Crop no_water_crop{0, 7, 50};   
    Plant plant(no_water_crop);
    for (int day = 0; day < 7; day++) {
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

TEST(PlantWatering, PumpkinNotWateredForThreeDaysHasThreeLostWater) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    plant.advance_day();
    plant.advance_day();
    plant.advance_day();
    EXPECT_EQ(plant.get_lost_water(), 3);
}

TEST(PlantWatering, PumpkinWateredEveryDayHasZeroLostWater) {
    Crop pumpkin{1,7,50};
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, StrawberryWateredOnlyOnceADayForTwoDaysHasTwoLostWater) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    
    for (int day = 0; day < 2; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));  // hacemos solo el primer riego del dia
        plant.advance_day();
    }
    EXPECT_EQ(plant.get_lost_water(), 2);
}

TEST(PlantWatering, CropWithZeroWaterPerDayNeededHasZeroLostWater) { 
    Crop no_water_crop{0, 7, 100};
    Plant plant(no_water_crop);
    plant.advance_day();
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, JustPlantedPumpkinHasZeroLostWater) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, StrawberryWateredTwiceADayForTwoDaysHasZeroLostWater) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    for (int day = 0; day < 2; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);
    }
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, PumpkinWateredEveryOtherDayHasLostWaterOnlyOnSkippedDays) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    water_and_advance(plant, 0, pumpkin.water_per_day);   // dia 0 regado
    plant.advance_day();                                  // dia 1 no regado
    water_and_advance(plant, 2, pumpkin.water_per_day);   // dia 2 regado
    plant.advance_day();                                  // dia 3 no regado
    EXPECT_EQ(plant.get_lost_water(), 2);
}


/***********/


TEST(PlantWaterDelay, NewPlantHasNoDelay) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, WateringAtWindowOpeningHasNoDelay) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(0));
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, LateWateringAddsMinutesSinceWindowOpened) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(100));
    EXPECT_EQ(plant.get_water_delay(), 100);
}

TEST(PlantWaterDelay, RejectedWateringDoesNotAddDelay) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(100));
    EXPECT_FALSE(plant.water(500));
    EXPECT_EQ(plant.get_water_delay(), 100);
}

TEST(PlantWaterDelay, DelayAccumulatesAcrossDays) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    EXPECT_TRUE(plant.water(100));
    plant.advance_day();
    EXPECT_TRUE(plant.water(DAY_LENGTH_MINUTES + 50));
    EXPECT_EQ(plant.get_water_delay(), 150);
}

TEST(PlantWaterDelay, StrawberryDelayIsMeasuredFromEachWindow) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    EXPECT_TRUE(plant.water(700));   // cubre la ventana que abrió en el minuto 0
    EXPECT_TRUE(plant.water(700));   // cubre la que abrió en el minuto 600
    EXPECT_EQ(plant.get_water_delay(), 800);
}

TEST(PlantWaterDelay, StrawberryOnTimeHasNoDelay) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    EXPECT_TRUE(plant.water(0));
    EXPECT_TRUE(plant.water(600));
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, CropWithoutWateringHasNoDelay) {
    Crop no_water_crop{0, 7, 50};
    Plant plant(no_water_crop);
    EXPECT_FALSE(plant.water(500));
    EXPECT_EQ(plant.get_water_delay(), 0);
}


/***********/


TEST(PlantReadyInstant, NewPlantHasNoReadyInstant) {
    Plant plant(Crop{1, 7, 50});
    EXPECT_FALSE(plant.get_ready_since().has_value());
}

TEST(PlantReadyInstant, SixWateredDaysHaveNoReadyInstant) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.get_ready_since().has_value());
}

TEST(PlantReadyInstant, ReadyInstantIsStartOfTheDayAfterTheLastGrowthDay) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 7 * DAY_LENGTH_MINUTES);  // se usa * por el optional
}

TEST(PlantReadyInstant, ReadyInstantIsNotOverwrittenOnLaterDays) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 10; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 7 * DAY_LENGTH_MINUTES); 
}


TEST(PlantReadyInstant, SkippedDayDelaysReadyInstant) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 8; day++) {
        if (day == 3) {
            plant.advance_day();    // día sin riego no crece
        } else {
            water_and_advance(plant, day, pumpkin.water_per_day);
        }
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 8 * DAY_LENGTH_MINUTES);
}

TEST(PlantReadyInstant, StrawberryIsReadyAfterFourWateredDays) {
    Crop strawberry{2, 4, 25};
    Plant plant(strawberry);
    for (int day = 0; day < 4; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 4 * DAY_LENGTH_MINUTES);
}


/***********/


TEST(PlantGrowthStage, NewPlantIsInFirstStage) {
    Plant plant(Crop{1, 7, 50});
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStage, UnwateredPlantStaysInFirstStage) {
    Plant plant(Crop{1, 7, 50});
    for (int day = 0; day < 5; day++) {
        plant.advance_day();
    }
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStage, StageNeverDecreasesWhileGrowing) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    int previous = plant.growth_stage();
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
        EXPECT_GE(plant.growth_stage(), previous);
        previous = plant.growth_stage();
    }
}

TEST(PlantGrowthStage, ReadyPlantIsInLastStage) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, PlantOneDayAwayIsNotInLastStage) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_LT(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, StageDoesNotExceedLastStage) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 12; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, CropWithZeroGrowthDaysIsInLastStage) {
    Plant plant(Crop{1, 0, 50});
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}


/***********/


TEST(PlantGrowthStageInDay, EachWateringAdvancesTheStageWithinTheDay) {
    Plant plant(Crop{3, 2, 12});
    EXPECT_EQ(plant.growth_stage(), 0);
    EXPECT_TRUE(plant.water(0));
    EXPECT_EQ(plant.growth_stage(), 0);
    EXPECT_TRUE(plant.water(400));
    EXPECT_EQ(plant.growth_stage(), 1);
    EXPECT_TRUE(plant.water(800));
    EXPECT_EQ(plant.growth_stage(), 2);
}

TEST(PlantGrowthStageInDay, ClosingAFullyWateredDayKeepsTheStage) {
    Plant plant(Crop{3, 2, 12});
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(plant.water(i * 400));
    }
    int before = plant.growth_stage();
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), before);
}

TEST(PlantGrowthStageInDay, ClosingAnIncompleteDayLosesThePartialProgress) {
    Plant plant(Crop{3, 2, 12});
    EXPECT_TRUE(plant.water(0));
    EXPECT_TRUE(plant.water(400));
    EXPECT_EQ(plant.growth_stage(), 1);
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStageInDay, ShortCropShowsAllStagesDuringItsCycle) {
    Plant plant(Crop{3, 2, 12});
    std::set<int> seen;
    seen.insert(plant.growth_stage());
    for (int day = 0; day < 2; day++) {
        for (int i = 0; i < 3; i++) {
            EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES + i * 400));
            seen.insert(plant.growth_stage());
        }
        plant.advance_day();
        seen.insert(plant.growth_stage());
    }
    EXPECT_EQ(seen.size(), static_cast<size_t>(GROWTH_STAGES));
}

TEST(PlantGrowthStageInDay, LastStageOnlyAppearsOnceTheDayCloses) {
    Crop pumpkin{1, 7, 50};
    Plant plant(pumpkin);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.water(6 * DAY_LENGTH_MINUTES));
    EXPECT_LT(plant.growth_stage(), GROWTH_STAGES - 1);
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStageInDay, CropWithoutWateringProgressesByDays) {
    Plant plant(Crop{0, 4, 10});
    plant.advance_day();
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), 2);
}
