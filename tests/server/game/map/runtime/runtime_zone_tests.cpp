#include <cstdint>
#include <map>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "../../../../../common/constants.h"
#include "common/map/content_type.h"
#include "common/map/tile_flags.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/map/runtime/runtime_map.h"
#include "server/game/map/runtime/runtime_subzone.h"
#include "server/game/map/runtime/runtime_tile.h"
#include "server/game/map/runtime/runtime_zone.h"
#include "server/game/map/tile_position.h"
#include "server/game/plant/crop_data.h"
#include "server/game/plant/plant.h"

namespace {

const TilePosition PLOT(3, 4);

RuntimeSubzone farm_with_tile(RuntimeTile&& tile) {
    std::map<TilePosition, RuntimeTile> tiles;
    tiles.emplace(PLOT, std::move(tile));
    return RuntimeSubzone(0, std::move(tiles));
}

RuntimeSubzone farm_with_ready_plant(CropType type) {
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
RuntimeSubzone farm_with_empty_tile(bool tilled) {
    RuntimeTile tile;
    tile.tilled = tilled;
    return farm_with_tile(std::move(tile));
}

// granja con un tile arado y una planta recien puesta
RuntimeSubzone farm_with_new_plant(CropType type) {
    RuntimeTile tile;
    tile.tilled = true;
    tile.content = Plant(crop_data(type), type);
    return farm_with_tile(std::move(tile));  // o armá el mapa como en los otros helpers
}

}  // namespace


TEST(RuntimeZoneHarvest, ACropThatDoesNotRegrowLeavesTheTileEmptyAfterHarvest) {
    RuntimeSubzone zone = farm_with_ready_plant(CropType::PUMPKIN);
    int now = 7 * DAY_LENGTH_MINUTES;
    ASSERT_TRUE(zone.has_plant(PLOT));

    auto crop = zone.harvest(PLOT, now, 0.5);

    ASSERT_NE(crop, nullptr);
    EXPECT_FALSE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHarvest, AStrawberryStaysInTheTileAfterHarvest) {
    RuntimeSubzone zone = farm_with_ready_plant(CropType::STRAWBERRY);
    ASSERT_TRUE(zone.has_plant(PLOT));

    auto crop = zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5);

    ASSERT_NE(crop, nullptr);
    EXPECT_TRUE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHarvest, HarvestingAPlantThatIsNotReadyDoesNotRemoveIt) {
    RuntimeSubzone zone = farm_with_ready_plant(CropType::STRAWBERRY);

    // rebrota entonces ya no esta lista
    ASSERT_NE(zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5), nullptr);

    auto second = zone.harvest(PLOT, 4 * DAY_LENGTH_MINUTES, 0.5);

    EXPECT_EQ(second, nullptr);
    EXPECT_TRUE(zone.has_plant(PLOT));
}

TEST(RuntimeSubzoneMining, GoldOreRequiresFourHitsBeforeItCanBeExtracted) {
    RuntimeSubzone zone = farm_with_empty_tile(false);
    ASSERT_TRUE(zone.set_tile_content(PLOT, OreType::GOLD));

    EXPECT_FALSE(zone.damage_ore(PLOT, 4));
    EXPECT_FALSE(zone.damage_ore(PLOT, 4));
    EXPECT_FALSE(zone.damage_ore(PLOT, 4));
    EXPECT_TRUE(zone.damage_ore(PLOT, 4));

    ASSERT_TRUE(zone.remove_tile_content(PLOT));
    EXPECT_FALSE(zone.damage_ore(PLOT, 4));
}


/*******/


TEST(RuntimeZoneTill, TillSetsTileAsTilled) {
    RuntimeSubzone zone = farm_with_empty_tile(false);
    ASSERT_FALSE(zone.is_tilled(PLOT));

    zone.till(PLOT);

    EXPECT_TRUE(zone.is_tilled(PLOT));
}


/********/


TEST(RuntimeZoneWatering, APlantThatNeedsWaterAndGetsWaterDoesNotNeedWaterAnymore) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::PUMPKIN);
    ASSERT_NE(zone.get_tile_info(PLOT, 0).flags &
                      static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER),
              0);

    zone.water_plant(PLOT, 0);

    EXPECT_EQ(zone.get_tile_info(PLOT, 0).flags &
                      static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER),
              0);
}

TEST(RuntimeZoneWatering, WateringTwiceInTheSameWindowDoesNothing) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::PUMPKIN);

    zone.water_plant(PLOT, 0);
    zone.water_plant(PLOT, 0);

    EXPECT_EQ(zone.get_tile_info(PLOT, 0).flags &
                      static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER),
              0);
}

TEST(RuntimeZoneWatering, UpdatePlantsReportsWhenASecondWateringWindowOpens) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::STRAWBERRY);
    ASSERT_TRUE(zone.water_plant(PLOT, 0));

    EXPECT_TRUE(zone.update_plants(599).empty());
    const auto changed_tiles = zone.update_plants(600);

    ASSERT_EQ(changed_tiles.size(), 1);
    EXPECT_NE(changed_tiles.front().flags & static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER),
              0);
}

TEST(RuntimeZoneWatering, AdvancingDayReturnsUpdatedPlantTiles) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::PUMPKIN);

    const auto changed_tiles = zone.advance_day();

    ASSERT_EQ(changed_tiles.size(), 1);
    EXPECT_EQ(changed_tiles.front().type, ContentType::PLANT);
}

TEST(RuntimeZoneWatering, RuntimeZonePropagatesSubzoneDailyPlantUpdates) {
    std::map<SubzoneID, RuntimeSubzone> subzones;
    subzones.emplace(1, farm_with_new_plant(CropType::PUMPKIN));
    RuntimeZone zone(ZoneType::DUNGEON, std::move(subzones));

    const auto changed_tiles = zone.advance_day();

    ASSERT_EQ(changed_tiles.size(), 1);
    EXPECT_EQ(changed_tiles.front().first, 1);
    EXPECT_EQ(changed_tiles.front().second.type, ContentType::PLANT);
}

TEST(RuntimeZoneWatering, RuntimeMapPropagatesZoneAndSubzoneDailyPlantUpdates) {
    std::map<SubzoneID, RuntimeSubzone> subzones;
    subzones.emplace(0, farm_with_new_plant(CropType::PUMPKIN));
    std::map<ZoneType, RuntimeZone> zones;
    zones.emplace(ZoneType::FARM, RuntimeZone(ZoneType::FARM, std::move(subzones)));
    RuntimeMap map(std::move(zones));

    const auto changed_tiles = map.advance_day();

    ASSERT_EQ(changed_tiles.size(), 1);
    const auto& [zone, subzone, tile] = changed_tiles.front();
    EXPECT_EQ(zone, ZoneType::FARM);
    EXPECT_EQ(subzone, 0);
    EXPECT_EQ(tile.type, ContentType::PLANT);
}

TEST(RuntimeZoneHasPlant, ATilledTileWithoutAPlantHasNoPlant) {
    RuntimeSubzone zone = farm_with_empty_tile(true);

    EXPECT_FALSE(zone.has_plant(PLOT));
}

TEST(RuntimeZoneHasPlant, ATilledTileWithAPlantHasPlant) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::PUMPKIN);

    EXPECT_TRUE(zone.has_plant(PLOT));
}


/*******/


TEST(RuntimeZoneSetTileContent, EmptyContentCannotBePlaced) {
    RuntimeSubzone zone = farm_with_empty_tile(true);

    bool placed = zone.set_tile_content(PLOT, std::monostate{});

    EXPECT_FALSE(placed);
}

TEST(RuntimeZoneSetTileContent, APlantCannotBePlacedOnUntilledSoil) {
    RuntimeSubzone zone = farm_with_empty_tile(false);
    Plant plant(crop_data(CropType::PUMPKIN), CropType::PUMPKIN);

    bool placed = zone.set_tile_content(PLOT, std::move(plant));

    EXPECT_FALSE(placed);
    EXPECT_FALSE(zone.has_content(PLOT));
}

TEST(RuntimeZoneSetTileContent, AnOccupiedTileCannotBeUsedAgain) {
    RuntimeSubzone zone = farm_with_new_plant(CropType::PUMPKIN);
    Plant potato(crop_data(CropType::POTATO), CropType::POTATO);

    bool placed = zone.set_tile_content(PLOT, std::move(potato));

    EXPECT_FALSE(placed);
    const auto tile = zone.get_tile_info(PLOT, 0);
    EXPECT_EQ(tile.type, ContentType::PLANT);
    EXPECT_EQ(tile.sub_type, static_cast<uint8_t>(CropType::PUMPKIN));
}
