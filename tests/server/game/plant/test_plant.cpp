#include <cstddef>
#include <set>

#include <gtest/gtest.h>

#include "../../../../common/constants.h"
#include "../../../../server/game/plant/plant.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/plant/crop_data.h"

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

void grow_one_day(Plant& plant, int day) {
    plant.water(day * DAY_LENGTH_MINUTES);
    plant.advance_day();
}

Plant ready_pumpkin(bool skip_first_day) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    int first = 0;
    if (skip_first_day) {
        plant.advance_day();
        first = 1;
    }
    for (int day = first; day < first + 7; day++) {
        plant.water(day * DAY_LENGTH_MINUTES);
        plant.advance_day();
    }
    return plant;
}

Plant ready_strawberry(bool skip_first_day) {
    CropData strawberry = crop_data(CropType::STRAWBERRY);
    Plant plant(strawberry, CropType::STRAWBERRY);
    int first = 0;
    if (skip_first_day) {
        plant.advance_day();
        first = 1;
    }
    for (int day = first; day < first + 4; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);
    }
    return plant;
}

}  // namespace

TEST(PlantGrowth, NewPlantIsNotReady) {
    CropData pumpkin{1, 7, 50};  // riegos por día, días hasta la cosecha, precio
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SixWateredDaysNotReady) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SevenWateredDaysReady) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, AReadyPlantStaysReadyAsDaysPass) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    plant.advance_day();  // cuando ya esta lista no se riega
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, NeverWateredPlantNeverGrows) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 10; day++) {
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, SkippedDayDelaysHarvest) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        if (day == 3) {
            plant.advance_day();  // día sin riego => no crece
        } else {
            water_and_advance(plant, day, pumpkin.water_per_day);
        }
    }
    EXPECT_FALSE(plant.ready_to_harvest());  // pasaron 7 dias, crecio 6  =>  esperamos falso

    water_and_advance(plant, 7, pumpkin.water_per_day);
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, StrawberryWateredOnceADayDoesNotGrow) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    for (int day = 0; day < 10; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));  // solo el primer riego
        plant.advance_day();
    }
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantGrowth, StrawberryFullyWateredGrows) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    for (int day = 0; day < 4; day++) {
        water_and_advance(plant, day,
                          strawberry.water_per_day);  // la regamos los días que son necesarios
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantGrowth, CropWithoutWateringGrowsOnItsOwn) {
    CropData no_water_crop{0, 7, 50};
    Plant plant(no_water_crop, CropType::STRAWBERRY);  // arreglar luego
    for (int day = 0; day < 7; day++) {
        plant.advance_day();
    }
    EXPECT_TRUE(plant.ready_to_harvest());
}


/***********/


TEST(PlantWatering, CropWithoutWateringNeverNeedsWater) {
    CropData no_water_crop{0, 7, 50};                  // planta que necesita 0 riegos por dia
    Plant plant(no_water_crop, CropType::STRAWBERRY);  // arreglar con un tipo válido
    EXPECT_FALSE(plant.needs_water(500));
    EXPECT_FALSE(plant.water(500));
}

TEST(PlantWatering, JustPlantedPumpkinNeedsWater) {
    int now = 0;
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.needs_water(now));
}

TEST(PlantWatering, DayPlantedNeedsWater) {
    int now = 500;  // mismo dia que se planto, ~8 horas
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.needs_water(now));
}

TEST(PlantWatering, SecondDayNeedsWater) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    plant.advance_day();
    EXPECT_TRUE(plant.needs_water(DAY_LENGTH_MINUTES));  // despues de un dia
}

TEST(PlantWatering, DoesntNeedWaterBeforeDayStarts) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    plant.advance_day();
    EXPECT_FALSE(plant.needs_water(DAY_LENGTH_MINUTES - 1));
}

TEST(PlantWatering, DayStartAccumulatesOverDays) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);

    for (int i = 0; i < 3; i++) {
        plant.advance_day();
    }

    // el día 4 empieza recién en el minuto 3*DAY_LENGTH_MINUTES = day_start
    EXPECT_FALSE(plant.needs_water(3 * DAY_LENGTH_MINUTES - 1));
    EXPECT_TRUE(plant.needs_water(3 * DAY_LENGTH_MINUTES));
}

TEST(PlantWatering, DoesntNeedWaterAfterWatering) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(500));
    EXPECT_FALSE(plant.needs_water(500));
}

TEST(PlantWatering, CantWaterTwice) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(500));
    EXPECT_FALSE(plant.water(500));
}

TEST(PlantWatering, CanWaterAfterOneDay) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(0));
    plant.advance_day();
    EXPECT_TRUE(plant.water(DAY_LENGTH_MINUTES));
}

TEST(PlantWatering, StrawberryNeedsSecondWateringWhenSecondWindowOpens) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    EXPECT_TRUE(plant.water(0));
    EXPECT_FALSE(plant.needs_water(599));  // todavia no abrio la ventana
    EXPECT_TRUE(plant.needs_water(600));
    EXPECT_TRUE(plant.water(600));
    EXPECT_FALSE(plant.needs_water(1199));  // este dia ya no necesita riegos
}

TEST(PlantWatering, PumpkinNotWateredForThreeDaysHasThreeLostWater) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    plant.advance_day();
    plant.advance_day();
    plant.advance_day();
    EXPECT_EQ(plant.get_lost_water(), 3);
}

TEST(PlantWatering, PumpkinWateredEveryDayHasZeroLostWater) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, StrawberryWateredOnlyOnceADayForTwoDaysHasTwoLostWater) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);

    for (int day = 0; day < 2; day++) {
        EXPECT_TRUE(plant.water(day * DAY_LENGTH_MINUTES));  // hacemos solo el primer riego del dia
        plant.advance_day();
    }
    EXPECT_EQ(plant.get_lost_water(), 2);
}

TEST(PlantWatering, CropWithZeroWaterPerDayNeededHasZeroLostWater) {
    CropData no_water_crop{0, 7, 100};
    Plant plant(no_water_crop, CropType::PUMPKIN);  // luego arreglar con un tipo válido
    plant.advance_day();
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, JustPlantedPumpkinHasZeroLostWater) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, StrawberryWateredTwiceADayForTwoDaysHasZeroLostWater) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    for (int day = 0; day < 2; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);
    }
    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantWatering, PumpkinWateredEveryOtherDayHasLostWaterOnlyOnSkippedDays) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    water_and_advance(plant, 0, pumpkin.water_per_day);  // dia 0 regado
    plant.advance_day();                                 // dia 1 no regado
    water_and_advance(plant, 2, pumpkin.water_per_day);  // dia 2 regado
    plant.advance_day();                                 // dia 3 no regado
    EXPECT_EQ(plant.get_lost_water(), 2);
}

TEST(PlantWatering, AReadyPlantDoesNotNeedWater) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        grow_one_day(plant, day);
    }
    ASSERT_TRUE(plant.ready_to_harvest());

    EXPECT_FALSE(plant.needs_water(7 * DAY_LENGTH_MINUTES));
}

TEST(PlantWatering, AReadyPlantDoesNotLoseWater) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        grow_one_day(plant, day);
    }
    ASSERT_TRUE(plant.ready_to_harvest());

    plant.advance_day();  // dos días más sin regar, ya está lista
    plant.advance_day();

    EXPECT_EQ(plant.get_lost_water(), 0);
}


/***********/


TEST(PlantWaterDelay, NewPlantHasNoDelay) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, WateringAtWindowOpeningHasNoDelay) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(0));
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, LateWateringAddsMinutesSinceWindowOpened) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(100));
    EXPECT_EQ(plant.get_water_delay(), 100);
}

TEST(PlantWaterDelay, RejectedWateringDoesNotAddDelay) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(100));
    EXPECT_FALSE(plant.water(500));
    EXPECT_EQ(plant.get_water_delay(), 100);
}

TEST(PlantWaterDelay, DelayAccumulatesAcrossDays) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(100));
    plant.advance_day();
    EXPECT_TRUE(plant.water(DAY_LENGTH_MINUTES + 50));
    EXPECT_EQ(plant.get_water_delay(), 150);
}

TEST(PlantWaterDelay, StrawberryDelayIsMeasuredFromEachWindow) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    EXPECT_TRUE(plant.water(700));  // cubre la ventana que abrió en el minuto 0
    EXPECT_TRUE(plant.water(700));  // cubre la que abrió en el minuto 600
    EXPECT_EQ(plant.get_water_delay(), 800);
}

TEST(PlantWaterDelay, StrawberryOnTimeHasNoDelay) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    EXPECT_TRUE(plant.water(0));
    EXPECT_TRUE(plant.water(600));
    EXPECT_EQ(plant.get_water_delay(), 0);
}

TEST(PlantWaterDelay, CropWithoutWateringHasNoDelay) {
    CropData no_water_crop{0, 7, 50};
    Plant plant(no_water_crop, CropType::PUMPKIN);  // luego arreglar con un tipo válido
    EXPECT_FALSE(plant.water(500));
    EXPECT_EQ(plant.get_water_delay(), 0);
}


/***********/


TEST(PlantReadyInstant, NewPlantHasNoReadyInstant) {
    Plant plant(CropData{1, 7, 50}, CropType::PUMPKIN);
    EXPECT_FALSE(plant.get_ready_since().has_value());
}

TEST(PlantReadyInstant, SixWateredDaysHaveNoReadyInstant) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_FALSE(plant.get_ready_since().has_value());
}

TEST(PlantReadyInstant, ReadyInstantIsStartOfTheDayAfterTheLastGrowthDay) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 7 * DAY_LENGTH_MINUTES);  // se usa * por el optional
}

TEST(PlantReadyInstant, ReadyInstantIsNotOverwrittenOnLaterDays) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    for (int day = 7; day < 10; day++) {
        plant.advance_day();
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 7 * DAY_LENGTH_MINUTES);
}

TEST(PlantReadyInstant, SkippedDayDelaysReadyInstant) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 8; day++) {
        if (day == 3) {
            plant.advance_day();  // día sin riego no crece
        } else {
            water_and_advance(plant, day, pumpkin.water_per_day);
        }
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 8 * DAY_LENGTH_MINUTES);
}

TEST(PlantReadyInstant, StrawberryIsReadyAfterFourWateredDays) {
    CropData strawberry{2, 4, 25};
    Plant plant(strawberry, CropType::STRAWBERRY);
    for (int day = 0; day < 4; day++) {
        water_and_advance(plant, day, strawberry.water_per_day);
    }
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 4 * DAY_LENGTH_MINUTES);
}


/***********/


TEST(PlantGrowthStage, NewPlantIsInFirstStage) {
    Plant plant(CropData{1, 7, 50}, CropType::PUMPKIN);
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStage, UnwateredPlantStaysInFirstStage) {
    Plant plant(CropData{1, 7, 50}, CropType::PUMPKIN);
    for (int day = 0; day < 5; day++) {
        plant.advance_day();
    }
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStage, StageNeverDecreasesWhileGrowing) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    int previous = plant.growth_stage();
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
        EXPECT_GE(plant.growth_stage(), previous);
        previous = plant.growth_stage();
    }
}

TEST(PlantGrowthStage, ReadyPlantIsInLastStage) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, PlantOneDayAwayIsNotInLastStage) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_LT(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, StageDoesNotExceedLastStage) {
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    for (int day = 7; day < 12; day++) {
        plant.advance_day();
    }
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStage, CropWithZeroGrowthDaysIsInLastStage) {
    Plant plant(CropData{1, 0, 50}, CropType::PUMPKIN);
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}


/***********/


TEST(PlantGrowthStageInDay, EachWateringAdvancesTheStageWithinTheDay) {
    Plant plant(CropData{3, 2, 12}, CropType::PUMPKIN);
    EXPECT_EQ(plant.growth_stage(), 0);
    EXPECT_TRUE(plant.water(0));
    EXPECT_EQ(plant.growth_stage(), 0);
    EXPECT_TRUE(plant.water(400));
    EXPECT_EQ(plant.growth_stage(), 1);
    EXPECT_TRUE(plant.water(800));
    EXPECT_EQ(plant.growth_stage(), 2);
}

TEST(PlantGrowthStageInDay, ClosingAFullyWateredDayKeepsTheStage) {
    Plant plant(CropData{3, 2, 12}, CropType::PUMPKIN);
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(plant.water(i * 400));
    }
    int before = plant.growth_stage();
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), before);
}

TEST(PlantGrowthStageInDay, ClosingAnIncompleteDayLosesThePartialProgress) {
    Plant plant(CropData{3, 2, 12}, CropType::PUMPKIN);
    EXPECT_TRUE(plant.water(0));
    EXPECT_TRUE(plant.water(400));
    EXPECT_EQ(plant.growth_stage(), 1);
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), 0);
}

TEST(PlantGrowthStageInDay, ShortCropShowsAllStagesDuringItsCycle) {
    Plant plant(CropData{3, 2, 12}, CropType::PUMPKIN);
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
    CropData pumpkin{1, 7, 50};
    Plant plant(pumpkin, CropType::PUMPKIN);
    for (int day = 0; day < 6; day++) {
        water_and_advance(plant, day, pumpkin.water_per_day);
    }
    EXPECT_TRUE(plant.water(6 * DAY_LENGTH_MINUTES));
    EXPECT_LT(plant.growth_stage(), GROWTH_STAGES - 1);
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), GROWTH_STAGES - 1);
}

TEST(PlantGrowthStageInDay, CropWithoutWateringProgressesByDays) {
    Plant plant(CropData{0, 4, 10}, CropType::PUMPKIN);
    plant.advance_day();
    plant.advance_day();
    EXPECT_EQ(plant.growth_stage(), 2);
}


/*******/


TEST(PlantWaterFactor, AFreshPlantHasFullWaterFactor) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    EXPECT_DOUBLE_EQ(plant.water_factor(), 1.0);
}

TEST(PlantWaterFactor, OneLostWateringCostsOneWindow) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    plant.advance_day();  // pasó un día sin regar => lost_water = 1
    EXPECT_DOUBLE_EQ(plant.water_factor(), 6.0 / 7.0);
}

TEST(PlantWaterFactor, LateWateringCostsPartOfAWindow) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    plant.water(600);  // se riega 600 minutos tarde
                       // un dia representa 1/7 de los riegos
                       // como se rego a la mitad, se pierde 1/14
                       // por eso esperamos 13/14
    EXPECT_DOUBLE_EQ(plant.water_factor(), 13.0 / 14.0);
}

TEST(PlantWaterFactor, NeverWateredPlantHasZeroWaterFactor) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int i = 0; i < 7; i++) {
        plant.advance_day();
    }
    EXPECT_DOUBLE_EQ(plant.water_factor(), 0.0);
}

TEST(PlantWaterFactor, WaterFactorCantBeNegative) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int i = 0; i < 15; i++) {
        plant.advance_day();
    }
    EXPECT_DOUBLE_EQ(plant.water_factor(), 0.0);
}

TEST(PlantWaterFactor, StrawberryWindowIsHalfADay) {
    Plant plant(crop_data(CropType::STRAWBERRY), CropType::STRAWBERRY);
    plant.water(0);       // primer riego a tiempo
    plant.advance_day();  // segundo riego perdido
    EXPECT_DOUBLE_EQ(plant.water_factor(), 7.0 / 8.0);
}

TEST(PlantWaterFactor, ACropThatNeedsNoWaterHasFullFactor) {
    Plant plant(CropData{0, 5, 10}, CropType::PUMPKIN);
    EXPECT_DOUBLE_EQ(plant.water_factor(), 1.0);
}


/********/


TEST(PlantHarvest, NotReadyPlantCantBeHarvested) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    EXPECT_EQ(plant.harvest(0, 1.0), nullptr);
}

TEST(PlantHarvest, AReadyPlantWateredOnTimeAndHarvestedOnTimeIsPerfect) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int day = 0; day < 7; day++) {
        plant.water(day * DAY_LENGTH_MINUTES);
        plant.advance_day();
    }
    ASSERT_TRUE(plant.ready_to_harvest());

    auto result = plant.harvest(7 * DAY_LENGTH_MINUTES, 1.0);

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->get_quality(), Quality::Perfect);
}

TEST(PlantHarvest, LateHarvestLowersQuality) {
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);
    for (int day = 0; day < 10; day++) {
        plant.water(day * DAY_LENGTH_MINUTES);
        plant.advance_day();
    }
    ASSERT_TRUE(plant.ready_to_harvest());

    auto result = plant.harvest(10 * DAY_LENGTH_MINUTES, 1.0);

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->get_quality(), Quality::Incredible);
}

TEST(PlantHarvest, BadWateringLowersTheQuality) {
    Plant plant = ready_pumpkin(true);

    // un dia sin regar entonces factor de riego 6/7, cosecha a tiempo, suerte 0: puntaje = 0.84
    auto result = plant.harvest(8 * DAY_LENGTH_MINUTES, 0.0);

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->get_quality(), Quality::Incredible);
}

TEST(PlantHarvest, LuckCanChangeTheLevel) {
    // riego 6/7 y 3 días tarde: puntaje = 0.39 + 0.1 * suerte
    Plant lucky = ready_pumpkin(true);
    Plant unlucky = ready_pumpkin(true);

    auto with_luck = lucky.harvest(11 * DAY_LENGTH_MINUTES, 1.0);       // 0.49
    auto without_luck = unlucky.harvest(11 * DAY_LENGTH_MINUTES, 0.0);  // 0.39

    ASSERT_NE(with_luck, nullptr);
    ASSERT_NE(without_luck, nullptr);
    EXPECT_EQ(with_luck->get_quality(), Quality::Incredible);
    EXPECT_EQ(without_luck->get_quality(), Quality::Excellent);
}


/*****/


TEST(PlantHarvestOnce, ANonRegrowingCropCannotBeHarvestedTwice) {
    Plant plant = ready_pumpkin(false);

    auto first = plant.harvest(7 * DAY_LENGTH_MINUTES, 0.5);
    auto second = plant.harvest(7 * DAY_LENGTH_MINUTES, 0.5);

    EXPECT_NE(first, nullptr);
    EXPECT_EQ(second, nullptr);
}

TEST(PlantHarvestOnce, ANonRegrowingCropIsFinishedAfterHarvest) {
    Plant plant = ready_pumpkin(false);
    ASSERT_FALSE(plant.is_finished());

    plant.harvest(7 * DAY_LENGTH_MINUTES, 0.5);

    EXPECT_TRUE(plant.is_finished());
}


/*******/


TEST(PlantRegrow, StrawberryDoesNotFinishWhenHarvested) {
    Plant plant = ready_strawberry(false);
    ASSERT_TRUE(plant.ready_to_harvest());
    ASSERT_FALSE(plant.is_finished());

    auto harvested_strawberry = plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5);

    ASSERT_NE(harvested_strawberry, nullptr);
    EXPECT_FALSE(plant.is_finished());
}

TEST(PlantRegrow, StrawberryIsNotReadyAfterHarvesting) {
    Plant plant = ready_strawberry(false);
    ASSERT_TRUE(plant.ready_to_harvest());  // estaba lista antes

    auto crop = plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5);

    ASSERT_NE(crop, nullptr);
    EXPECT_FALSE(plant.ready_to_harvest());
}

TEST(PlantRegrow, StrawberryIsReadyAgainAfterTwoWateredDays) {
    Plant plant = ready_strawberry(false);
    plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5);

    water_and_advance(plant, 4, 2);  // riega primer dia post cosecha
    ASSERT_FALSE(plant.ready_to_harvest());

    water_and_advance(plant, 5, 2);  // completa riegos post cosecha
    EXPECT_TRUE(plant.ready_to_harvest());
}

TEST(PlantRegrow, TheReadyInstantIsClearedWhenItRegrows) {
    Plant plant = ready_strawberry(false);
    plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5);
    EXPECT_FALSE(plant.get_ready_since().has_value());

    water_and_advance(plant, 4, 2);
    water_and_advance(plant, 5, 2);
    ASSERT_TRUE(plant.get_ready_since().has_value());
    EXPECT_EQ(*plant.get_ready_since(), 6 * DAY_LENGTH_MINUTES);
}

TEST(PlantRegrow, HarvestDayDoesNotCountAsADayWithMissedWaterings) {
    Plant plant = ready_strawberry(false);
    ASSERT_NE(plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5), nullptr);

    plant.advance_day();  // termina el dia de la cosecha y no se rego

    EXPECT_EQ(plant.get_lost_water(), 0);
}

TEST(PlantRegrow, TheDayAfterTheHarvestCountsMissedWaterings) {
    Plant plant = ready_strawberry(false);
    ASSERT_NE(plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5), nullptr);

    plant.advance_day();  // el dia de la cosecha no cuenta riegos perdidos
    plant.advance_day();  // el siguiente dia si y deberían perderse dos

    EXPECT_EQ(plant.get_lost_water(), 2);
}

TEST(PlantRegrow, TheSecondCycleStartsWithFullWaterFactor) {
    Plant plant = ready_strawberry(true);  // los primeros dias con un día sin regar
    ASSERT_LT(plant.water_factor(), 1.0);

    ASSERT_NE(plant.harvest(5 * DAY_LENGTH_MINUTES, 0.5), nullptr);

    EXPECT_DOUBLE_EQ(plant.water_factor(), 1.0);
}

TEST(PlantRegrow, TheSecondCycleDoesNotKeepsTheWateringDelay) {
    Plant plant(crop_data(CropType::STRAWBERRY), CropType::STRAWBERRY);
    for (int day = 0; day < 4; day++) {
        plant.water(day * DAY_LENGTH_MINUTES + 100);  // 100 minutos tarde
        plant.water(day * DAY_LENGTH_MINUTES +
                    700);  // la ventana abrio en el 600 entonces 100 tarde
        plant.advance_day();
    }
    ASSERT_LT(plant.water_factor(), 1.0);

    ASSERT_NE(plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5), nullptr);

    EXPECT_DOUBLE_EQ(plant.water_factor(), 1.0);
}

TEST(PlantRegrow, TheSecondCycleIsJudgedOverTwoDays) {
    Plant plant = ready_strawberry(false);
    plant.harvest(4 * DAY_LENGTH_MINUTES, 0.5);

    water_and_advance(plant, 4, 2);
    plant.water(5 *
                DAY_LENGTH_MINUTES);  // solo el primer riego del dia 5 (el de despues de cosechar)
    plant.advance_day();              // se pierde un riego
    water_and_advance(plant, 6, 2);   // segundo dia de crecimiento
    ASSERT_TRUE(plant.ready_to_harvest());

    EXPECT_DOUBLE_EQ(plant.water_factor(), 0.75);
}
