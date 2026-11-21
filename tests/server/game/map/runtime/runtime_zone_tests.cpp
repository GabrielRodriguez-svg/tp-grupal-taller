#include <map>
#include <utility>

#include <gtest/gtest.h>

#include "../../../../../common/constants.h"
#include "../../../../../server/game/map/runtime/runtime_zone.h"

namespace {

const TilePosition PLOT(3, 4);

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

    std::map<TilePosition, RuntimeTile> tiles;
    tiles.emplace(PLOT, std::move(tile));

    std::map<SubzoneID, RuntimeSubzone> subzones;
    subzones.emplace(0, RuntimeSubzone(0, std::move(tiles)));
    return RuntimeZone(ZoneType::FARM, std::move(subzones));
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
