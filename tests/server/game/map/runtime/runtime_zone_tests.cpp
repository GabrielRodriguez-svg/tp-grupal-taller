#include <map>
#include <utility>

#include <gtest/gtest.h>

#include "../../../../../common/constants.h"
#include "../../../../../server/game/map/runtime/runtime_zone.h"

namespace {

const TilePosition PLOT(3, 4);

RuntimeZone farm_with_tile(RuntimeTile&& tile) {
    std::map<TilePosition, RuntimeTile> tiles;
    tiles.emplace(PLOT, std::move(tile));

    std::map<SubzoneID, RuntimeSubzone> subzones;
    subzones.emplace(0, RuntimeSubzone(0, std::move(tiles)));
    return RuntimeZone(ZoneType::FARM, std::move(subzones));
}

RuntimeZone farm_with_ready_plant(CropType type) {
    CropData data = crop_data(type);
    Plant plant(data, type);
    for (int day = 0; day < data.days_to_harvest; day++) {
        for (int i = 0; i < data.water_per_day; i++) {
            plant.water(day * DAY_LENGTH_MINUTES + i * (DAY_LENGTH_MINUTES / data.water_per_day));
        }
        plant.advance_day();
    }

    RuntimeTile tile;
    tile.tilled = true;
    tile.content = std::move(plant);

    return farm_with_tile(std::move(tile));
}

// granja con un solo tile vacio
RuntimeZone farm_with_empty_tile(bool tilled) {
    RuntimeTile tile;
    tile.tilled = tilled;
    return farm_with_tile(std::move(tile));
}

// granja con un tile arado y una planta recien puesta
RuntimeZone farm_with_new_plant(CropType type) {
    RuntimeTile tile;
    tile.tilled = true;
    tile.content = Plant(crop_data(type), type);
    return farm_with_tile(std::move(tile));   // o armá el mapa como en los otros helpers
}

} //namespace


TEST(RuntimeZoneHarvest, ACropThatDoesNotRegrowLeavesTheTileEmptyAfterHarvest) {
    RuntimeZone zone = farm_with_ready_plant(CropType::PUMPKIN);
    int now = 7 * DAY_LENGTH_MINUTES;
    ASSERT_TRUE(zone.has_plant(PLOT));

    auto crop = zone.harvest(PLOT, now, 0.5);

    ASSERT_NE(crop, nullptr);
    EXPECT_FALSE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHarvest, AStrawberryStaysInTheTileAfterHarvest) {
    RuntimeZone zone = farm_with_ready_plant(CropType::STRAWBERRY);
    ASSERT_TRUE(zone.has_plant(PLOT));

    auto crop = zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5);

    ASSERT_NE(crop, nullptr);
    EXPECT_TRUE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHarvest, HarvestingAPlantThatIsNotReadyDoesNotRemoveIt) {
    RuntimeZone zone = farm_with_ready_plant(CropType::STRAWBERRY);
    
    // rebrota entonces ya no esta lista
    ASSERT_NE(zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5), nullptr);  

    auto second = zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5);

    EXPECT_EQ(second, nullptr);
    EXPECT_TRUE(zone.has_plant(PLOT));
}


/*******/


TEST(RuntimeZoneTill, TillSetsTileAsTilled) { 
    RuntimeZone zone = farm_with_empty_tile(false);
    ASSERT_FALSE(zone.is_tilled(PLOT));

    zone.till(PLOT);

    EXPECT_TRUE(zone.is_tilled(PLOT));
}


/********/


TEST(RuntimeZoneWatering, APlantThatNeedsWaterAndGetsWaterDoesNotNeedWaterAnymore) {
    RuntimeZone zone = farm_with_new_plant(CropType::PUMPKIN);
    ASSERT_TRUE(zone.needs_water(PLOT, 0));

    zone.water_plant(PLOT, 0);

    EXPECT_FALSE(zone.needs_water(PLOT, 0));
}

TEST(RuntimeZoneWatering, WateringTwiceInTheSameWindowDoesNothing) {
    RuntimeZone zone = farm_with_new_plant(CropType::PUMPKIN);

    zone.water_plant(PLOT, 0);
    zone.water_plant(PLOT, 0);

    EXPECT_FALSE(zone.needs_water(PLOT, 0));
}

TEST(RuntimeZoneHasPlant, ATilledTileWithoutAPlantHasNoPlant) {
    RuntimeZone zone = farm_with_empty_tile(true);

    EXPECT_FALSE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHasPlant, ATilledTileWithAPlantHasPlant) {
    RuntimeZone zone = farm_with_new_plant(CropType::PUMPKIN);

    EXPECT_TRUE(zone.has_plant(PLOT));
}


/*******/


TEST(RuntimeZoneSetTileContent, EmptyContentCannotBePlaced) {
    RuntimeZone zone = farm_with_empty_tile(true);

    bool placed = zone.set_tile_content(PLOT, std::monostate{});

    EXPECT_FALSE(placed);
}

TEST(RuntimeZoneSetTileContent, APlantCannotBePlacedOnUntilledSoil) {
    RuntimeZone zone = farm_with_empty_tile(false);
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);

    bool placed = zone.set_tile_content(PLOT, std::move(plant));

    EXPECT_FALSE(placed);
    const RuntimeTile& tile = zone.get_subzone().get_tile(PLOT);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(tile.content));
}

TEST(RuntimeZoneSetTileContent, AnOccupiedTileCannotBeUsedAgain) {
    RuntimeZone zone = farm_with_new_plant(CropType::PUMPKIN);
    Plant potato(crop_data(CropType::POTATO), CropType::POTATO);

    bool placed = zone.set_tile_content(PLOT, std::move(potato));

    EXPECT_FALSE(placed);
    const RuntimeTile& tile = zone.get_subzone().get_tile(PLOT);
    EXPECT_EQ(std::get<Plant>(tile.content).get_type(), CropType::PUMPKIN);
}
