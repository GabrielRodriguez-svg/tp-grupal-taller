#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../../../common/loader/json_manager.h"
#include "../../../common/loader/map_loader.h"
#include "../../../common/loader/zone_loader.h"
#include "../../../common/printer.h"
#include "../../../common/tile_codec.h"
#include "../../../server/game/map/game_map.h"
#include "../../../server/game/map/zone.h"
#include "common/map/layer_type.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"

namespace {

namespace fs = std::filesystem;

constexpr int GRASS = static_cast<int>(TileType::GRASS);
constexpr int COBBLE = static_cast<int>(TileType::COBBLE);
constexpr int GROUND = static_cast<int>(LayerType::LAND);
constexpr int STRUCTURES = static_cast<int>(LayerType::STRUCTURES);

constexpr int FARM = static_cast<int>(ZoneType::FARM);
constexpr int HOUSE = static_cast<int>(ZoneType::HOUSE);
constexpr int DUNGEON = static_cast<int>(ZoneType::DUNGEON);

/*
    Helpers que arman JSON en formato v2 como string.
    Cada test escribe solo lo que necesita y el resto queda en valores por defecto.

    Formato v2 (el de la granja ya generada):
      zona:     format_version, type, width, height, tile_size, subzones[]
      subzona:  subzone, layers[], triggers[]
      trigger:  x, y, to{type, level, x, y}
*/
std::string rows_with(int width, int height, int fill, int x = -1, int y = -1, int value = 0) {
    std::ostringstream out;
    out << "[";
    for (int row = 0; row < height; ++row) {
        out << (row ? "," : "") << "[";
        for (int col = 0; col < width; ++col) {
            out << (col ? "," : "") << ((col == x && row == y) ? value : fill);
        }
        out << "]";
    }
    out << "]";
    return out.str();
}

std::string layer_json(int type, const std::string& tiles) {
    return "{\"type\":" + std::to_string(type) + ",\"tiles\":" + tiles + "}";
}

std::string join(const std::vector<std::string>& parts) {
    std::string result;
    for (size_t i = 0; i < parts.size(); ++i) {
        result += (i ? "," : "") + parts[i];
    }
    return result;
}

std::string trigger_json(int x, int y, int to_type, int to_level, int to_x, int to_y) {
    return "{\"x\":" + std::to_string(x) + ",\"y\":" + std::to_string(y) +
           ",\"to\":{\"type\":" + std::to_string(to_type) +
           ",\"subzone\":" + std::to_string(to_level) + ",\"x\":" + std::to_string(to_x) +
           ",\"y\":" + std::to_string(to_y) + "}}";
}

std::string subzone_json(int id, const std::vector<std::string>& layers,
                         const std::vector<std::string>& triggers = {}) {
    return "{\"subzone\":" + std::to_string(id) + ",\"layers\":[" + join(layers) +
           "],\"triggers\":[" + join(triggers) + "]}";
}

std::string zone_json(int type, int width, int height, const std::vector<std::string>& subzones,
                      int version = 2) {
    return "{\"format_version\":" + std::to_string(version) + ",\"type\":" + std::to_string(type) +
           ",\"width\":" + std::to_string(width) + ",\"height\":" + std::to_string(height) +
           ",\"subzones\":[" + join(subzones) + "]}";
}

std::string reference_rows(int width, int height, const std::string& fill, int x = -1, int y = -1,
                           const std::string& value = "EMPTY") {
    std::ostringstream out;
    out << "[";
    for (int row = 0; row < height; ++row) {
        out << (row ? "," : "") << "[";
        for (int col = 0; col < width; ++col) {
            const auto& reference = (col == x && row == y) ? value : fill;
            out << (col ? "," : "") << "\"" << reference << "\"";
        }
        out << "]";
    }
    out << "]";
    return out.str();
}

std::string v5_layer_json(const std::string& tiles, int type = -1) {
    const auto type_field = type < 0 ? "" : "\"type\":" + std::to_string(type) + ",";
    return "{" + type_field + "\"tiles\":" + tiles + "}";
}

std::string v5_subzone_json(int id, int width, int height, std::vector<std::string> layers,
                            const std::vector<std::string>& triggers = {},
                            std::vector<std::string> collision = {},
                            const std::vector<std::string>& placements = {}) {
    std::vector<int> layer_types;
    for (size_t i = 0; i < layers.size(); ++i) {
        const auto type_field = layers[i].find("\"type\":");
        int type = static_cast<int>(i);
        if (type_field != std::string::npos) {
            type = std::stoi(layers[i].substr(type_field + 7));
        } else {
            while (std::find(layer_types.begin(), layer_types.end(), type) != layer_types.end()) {
                ++type;
            }
            layers[i].insert(1, "\"type\":" + std::to_string(type) + ",");
        }
        layer_types.push_back(type);
    }
    while (layers.size() < 3) {
        int type = 0;
        while (std::find(layer_types.begin(), layer_types.end(), type) != layer_types.end()) {
            ++type;
        }
        layers.push_back(v5_layer_json(reference_rows(width, height, "EMPTY"), type));
        layer_types.push_back(type);
    }
    if (collision.empty()) {
        collision.resize(height, std::string(width, '0'));
    }
    std::ostringstream collision_rows;
    collision_rows << "[";
    for (size_t row = 0; row < collision.size(); ++row) {
        collision_rows << (row ? "," : "") << "\"" << collision[row] << "\"";
    }
    collision_rows << "]";

    return "{\"subzone\":" + std::to_string(id) + ",\"width\":" + std::to_string(width) +
           ",\"height\":" + std::to_string(height) + ",\"layers\":[" + join(layers) +
           "],\"collision\":" + collision_rows.str() + ",\"prefabPlacements\":[" +
           join(placements) + "]" + ",\"triggers\":[" + join(triggers) + "]}";
}

std::string prefab_placement_json(int layer, const std::string& prefab_id,
                                  const std::string& tileset_id, int x, int y) {
    return "{\"layer\":" + std::to_string(layer) + ",\"prefabId\":\"" + prefab_id +
           "\",\"tilesetId\":\"" + tileset_id + "\",\"x\":" + std::to_string(x) +
           ",\"y\":" + std::to_string(y) + "}";
}

std::string v5_zone_json(int type, const std::vector<std::string>& subzones) {
    return "{\"format_version\":5,\"type\":" + std::to_string(type) + ",\"subzones\":[" +
           join(subzones) + "]}";
}

// Una zona simple de w x h con una subzona, una capa de pasto y sin triggers
std::string simple_zone(int type = FARM, int width = 4, int height = 3) {
    return zone_json(type, width, height,
                     {subzone_json(0, {layer_json(GROUND, rows_with(width, height, GRASS))})});
}

std::string map_json(int id, const std::string& name, const std::vector<std::string>& files) {
    std::vector<std::string> zones;

    std::transform(files.begin(), files.end(), std::back_inserter(zones),
                   [](const auto& file) { return "{\"file\":\"" + file + "\"}"; });

    return "{\"id\":" + std::to_string(id) + ",\"name\":\"" + name + "\",\"zones\":[" +
           join(zones) + "]}";
}

class LoaderTest: public ::testing::Test {
protected:
    fs::path dir;
    JsonManager json_manager;
    Printer printer;
    TileCodec tile_codec;

    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() /
              (std::string("loader_") + info->test_suite_name() + "_" + info->name());
        fs::remove_all(dir);
        fs::create_directories(dir);
        tile_codec.load_from_json(
                write("tilesets.json",
                      R"({"tilesets":[{"id":"ground","image":"ground.png","tileSize":16,"columns":4,"rows":4},{"id":"water","image":"water.png","tileSize":16,"columns":2,"rows":2},{"id":"farm_land","image":"farm_land.png","tileSize":16,"columns":12,"rows":4}]})")
                        .string());
    }

    void TearDown() override { fs::remove_all(dir); }

    fs::path write(const std::string& name, const std::string& content) const {
        const auto path = dir / name;
        fs::create_directories(path.parent_path());
        std::ofstream file(path);
        file << content;
        return path;
    }
};

class ZoneLoaderTest: public LoaderTest {
protected:
    ZoneLoader loader{json_manager, printer, tile_codec};

    std::optional<Zone> load(const std::string& content) {
        return loader.load_zone_from_path(write("zone.json", content));
    }
};

class MapLoaderTest: public LoaderTest {
protected:
    MapLoader loader{json_manager, printer, tile_codec};

    std::optional<GameMap> load(const std::string& content) {
        return loader.load_map(write("map.json", content));
    }
};

}  // namespace

/*
    ZoneLoader: carga correcta
*/
TEST_F(ZoneLoaderTest, ALoadedZoneKeepsItsTypeAndDimensions) {
    const auto zone = load(simple_zone(FARM, 4, 3));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_type(), ZoneType::FARM);
    EXPECT_EQ(zone->get_dimensions().get_width(), 4u);
    EXPECT_EQ(zone->get_dimensions().get_height(), 3u);
}

TEST_F(ZoneLoaderTest, V5LoadsDimensionsForEachSubzone) {
    const auto zone = load(v5_zone_json(
            FARM, {v5_subzone_json(0, 3, 2, {v5_layer_json(reference_rows(3, 2, "ground:0,0"))}),
                   v5_subzone_json(1, 2, 4, {v5_layer_json(reference_rows(2, 4, "ground:1,0"))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_dimensions(0).get_width(), 3u);
    EXPECT_EQ(zone->get_dimensions(0).get_height(), 2u);
    EXPECT_EQ(zone->get_dimensions(1).get_width(), 2u);
    EXPECT_EQ(zone->get_dimensions(1).get_height(), 4u);
}

TEST_F(ZoneLoaderTest, V5UsesEachLayerTypeInsteadOfItsArrayPosition) {
    const auto zone = load(v5_zone_json(
            FARM, {v5_subzone_json(0, 1, 1,
                                   {v5_layer_json(reference_rows(1, 1, "water:1,0"), 2),
                                    v5_layer_json(reference_rows(1, 1, "ground:0,0"), 0),
                                    v5_layer_json(reference_rows(1, 1, "ground:2,0"), 3)})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, static_cast<LayerType>(2), 0, 0).get_id(),
              tile_codec.encode("water:1,0"));
    EXPECT_EQ(zone->get_tile(0, static_cast<LayerType>(0), 0, 0).get_id(),
              tile_codec.encode("ground:0,0"));
    EXPECT_EQ(zone->get_tile(0, static_cast<LayerType>(3), 0, 0).get_id(),
              tile_codec.encode("ground:2,0"));
}

TEST_F(ZoneLoaderTest, V5RejectsMissingOrOutOfRangeLayerTypes) {
    EXPECT_FALSE(
            load(R"({"format_version":5,"type":0,"subzones":[{"subzone":0,"width":1,"height":1,"layers":[{"tiles":[["EMPTY"]]}],"collision":["0"],"prefabPlacements":[],"triggers":[]}]})")
                    .has_value());
    EXPECT_FALSE(
            load(R"({"format_version":5,"type":0,"subzones":[{"subzone":0,"width":1,"height":1,"layers":[{"type":4,"tiles":[["EMPTY"]]}],"collision":["0"],"prefabPlacements":[],"triggers":[]}]})")
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5LoadsCollisionSeparatelyFromGraphicLayers) {
    const auto zone = load(v5_zone_json(
            FARM, {v5_subzone_json(0, 3, 2, {v5_layer_json(reference_rows(3, 2, "ground:0,0"))}, {},
                                   {"010", "001"})}));

    ASSERT_TRUE(zone.has_value());
    const auto& subzone = zone->get_subzone(0);
    ASSERT_TRUE(subzone.has_collision_matrix());
    EXPECT_FALSE(subzone.is_collision_blocked(0, 0));
    EXPECT_TRUE(subzone.is_collision_blocked(1, 0));
    EXPECT_TRUE(subzone.is_collision_blocked(2, 1));
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 1, 0).get_id(), 1u);
}

TEST_F(ZoneLoaderTest, V5MarksFarmLandReferencesWithoutMarkingOtherTiles) {
    const auto zone = load(v5_zone_json(
            FARM, {v5_subzone_json(
                          0, 2, 1,
                          {v5_layer_json(reference_rows(2, 1, "ground:0,0", 0, 0, "farm_land:3,2"),
                                         static_cast<int>(LayerType::LAND))})}));

    ASSERT_TRUE(zone.has_value());
    const auto& land = zone->get_subzone(0).get_layer(LayerType::LAND);
    EXPECT_TRUE(land.get_tile(0, 0, 2).is_farm_land());
    EXPECT_FALSE(land.get_tile(1, 0, 2).is_farm_land());
    EXPECT_EQ(land.get_tile(0, 0, 2).get_id(), tile_codec.encode("farm_land:3,2"));
}

TEST_F(ZoneLoaderTest, V5RetainsPrefabPlacementsWithoutChangingLayers) {
    const auto zone = load(v5_zone_json(
            FARM,
            {v5_subzone_json(0, 3, 2,
                             {v5_layer_json(reference_rows(3, 2, "ground:0,0")),
                              v5_layer_json(reference_rows(3, 2, "water:0,0"),
                                            static_cast<int>(LayerType::STRUCTURES))},
                             {}, {}, {prefab_placement_json(1, "pine_tree_3", "trees", 2, 1)})}));

    ASSERT_TRUE(zone.has_value());
    const auto& subzone = zone->get_subzone(0);
    ASSERT_EQ(subzone.get_prefab_placements().size(), 1u);
    const auto& placement = subzone.get_prefab_placements().front();
    EXPECT_EQ(placement.layer, 1u);
    EXPECT_EQ(placement.prefab_id, "pine_tree_3");
    EXPECT_EQ(placement.tileset_id, "trees");
    EXPECT_EQ(placement.x, 2u);
    EXPECT_EQ(placement.y, 1u);
    EXPECT_EQ(zone->get_tile(0, LayerType::STRUCTURES, 2, 1).get_id(), 17u);
}

TEST_F(ZoneLoaderTest, V5RejectsPrefabPlacementWithMissingField) {
    const std::string placement =
            R"({"layer":0,"prefabId":"pine_tree_3","tilesetId":"trees","x":0})";
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {}, {}, {placement})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsPrefabPlacementWithInvalidLayer) {
    EXPECT_FALSE(
            load(v5_zone_json(
                         FARM,
                         {v5_subzone_json(
                                 0, 2, 2, {v5_layer_json(reference_rows(2, 2, "ground:0,0"))}, {},
                                 {}, {prefab_placement_json(3, "pine_tree_3", "trees", 0, 0)})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsPrefabPlacementOutsideSubzone) {
    EXPECT_FALSE(
            load(v5_zone_json(
                         FARM,
                         {v5_subzone_json(
                                 0, 2, 2, {v5_layer_json(reference_rows(2, 2, "ground:0,0"))}, {},
                                 {}, {prefab_placement_json(0, "pine_tree_3", "trees", 2, 0)})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsPrefabPlacementWithIncorrectFieldTypes) {
    const std::string placement =
            R"({"layer":"0","prefabId":"pine_tree_3","tilesetId":"trees","x":0,"y":0})";
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {}, {}, {placement})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsCollisionWithIncorrectRowCount) {
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {}, {"00"})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsCollisionWithIncorrectRowLength) {
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 1,
                                               {v5_layer_json(reference_rows(2, 1, "ground:0,0"))},
                                               {}, {"0"})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsCollisionCharactersOtherThanZeroOrOne) {
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 1,
                                               {v5_layer_json(reference_rows(2, 1, "ground:0,0"))},
                                               {}, {"0x"})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RequiresCollisionMatrix) {
    const std::string subzone =
            "{\"subzone\":0,\"width\":1,\"height\":1,\"layers\":["
            "{\"tiles\":[[\"ground:0,0\"]]},"
            "{\"tiles\":[[\"EMPTY\"]]},"
            "{\"tiles\":[[\"EMPTY\"]]}],\"triggers\":[],\"prefabPlacements\":[]}";
    EXPECT_FALSE(load(v5_zone_json(FARM, {subzone})).has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsMissingPrefabPlacementsField) {
    const std::string subzone = "{\"subzone\":0,\"width\":1,\"height\":1,\"layers\":["
                                "{\"tiles\":[[\"ground:0,0\"]]},"
                                "{\"tiles\":[[\"EMPTY\"]]},"
                                "{\"tiles\":[[\"EMPTY\"]]}],\"collision\":[\"0\"],\"triggers\":[]}";
    EXPECT_FALSE(load(v5_zone_json(FARM, {subzone})).has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsIncorrectLayerCountRequiredByRuntime) {
    const std::string subzone = "{\"subzone\":0,\"width\":1,\"height\":1,\"layers\":["
                                "{\"tiles\":[[\"ground:0,0\"]]}],\"collision\":[\"0\"],"
                                "\"prefabPlacements\":[],\"triggers\":[]}";
    EXPECT_FALSE(load(v5_zone_json(FARM, {subzone})).has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsMissingTilesInLayer) {
    const std::string subzone = "{\"subzone\":0,\"width\":1,\"height\":1,\"layers\":[{},{},{}],"
                                "\"collision\":[\"0\"],\"prefabPlacements\":[],\"triggers\":[]}";
    EXPECT_FALSE(load(v5_zone_json(FARM, {subzone})).has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsIncorrectTopLevelFieldTypes) {
    EXPECT_FALSE(load(R"({"format_version":"5","type":0,"subzones":[]})").has_value());
    EXPECT_FALSE(load(R"({"format_version":5,"type":"farm","subzones":[]})").has_value());
    EXPECT_FALSE(load(R"({"format_version":5,"type":0,"subzones":{}})").has_value());
    EXPECT_FALSE(load(R"({"format_version":5,"type":0,"subzones":[{"subzone":0}]})").has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsInvalidSubzoneDimensionsAndIds) {
    const std::string valid_layers =
            R"("layers":[{"tiles":[["ground:0,0"]]},{"tiles":[["EMPTY"]]},{"tiles":[["EMPTY"]]}])";
    EXPECT_FALSE(load("{\"format_version\":5,\"type\":0,\"subzones\":[{\"subzone\":0,"
                      "\"width\":-1,\"height\":1," +
                      valid_layers +
                      ",\"collision\":[\"0\"],\"prefabPlacements\":[],\"triggers\":[]}]}")
                         .has_value());
    EXPECT_FALSE(load("{\"format_version\":5,\"type\":0,\"subzones\":[{\"subzone\":0,"
                      "\"width\":1,\"height\":0," +
                      valid_layers + ",\"collision\":[],\"prefabPlacements\":[],\"triggers\":[]}]}")
                         .has_value());
    EXPECT_FALSE(load(v5_zone_json(FARM, {v5_subzone_json(256, 1, 1,
                                                          {v5_layer_json(reference_rows(
                                                                  1, 1, "ground:0,0"))})}))
                         .has_value());
    EXPECT_FALSE(
            load(R"({"format_version":5,"type":0,"subzones":[{"subzone":0,"width":1.5,"height":1,"layers":[],"collision":["0"],"prefabPlacements":[],"triggers":[]}]})")
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsSubzonesThatAreNotObjects) {
    EXPECT_FALSE(load(v5_zone_json(FARM, {"null"})).has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsInvalidTriggerTypes) {
    const std::string trigger = R"({"x":"1","y":0,"to":{"type":1,"subzone":0,"x":1,"y":1}})";
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {trigger})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5EncodesTileReferencesInLayerOrderAndEmptyAsZero) {
    const auto zone = load(v5_zone_json(
            FARM,
            {v5_subzone_json(0, 2, 1,
                             {v5_layer_json(reference_rows(2, 1, "ground:0,0", 1, 0, "EMPTY")),
                              v5_layer_json(reference_rows(2, 1, "water:1,0"),
                                            static_cast<int>(LayerType::STRUCTURES))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 0, 0).get_id(), 1u);
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 1, 0).get_id(), 0u);
    EXPECT_EQ(zone->get_tile(0, LayerType::STRUCTURES, 0, 0).get_id(), 18u);
}

TEST_F(ZoneLoaderTest, V5KeepsTriggers) {
    const auto zone = load(v5_zone_json(
            FARM, {v5_subzone_json(0, 4, 3, {v5_layer_json(reference_rows(4, 3, "ground:0,0"))},
                                   {trigger_json(2, 1, HOUSE, 0, 1, 2)})}));

    ASSERT_TRUE(zone.has_value());
    const auto& target = zone->get_subzone(0).get_target(TilePosition(2, 1));
    EXPECT_EQ(target.get_zone(), ZoneType::HOUSE);
    EXPECT_EQ(static_cast<int>(target.get_subzone()), 0);
    EXPECT_EQ(target.get_x(), 1u);
    EXPECT_EQ(target.get_y(), 2u);
}

TEST_F(ZoneLoaderTest, V5RejectsTriggerWithMissingDestinationFields) {
    const std::string trigger = R"({"x":1,"y":1,"to":{"type":1,"subzone":0,"x":1}})";
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {trigger})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsTriggerOriginOutsideSubzone) {
    EXPECT_FALSE(
            load(v5_zone_json(FARM,
                              {v5_subzone_json(0, 2, 2,
                                               {v5_layer_json(reference_rows(2, 2, "ground:0,0"))},
                                               {trigger_json(2, 0, HOUSE, 0, 1, 1)})}))
                    .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsUnknownTileReferences) {
    EXPECT_FALSE(load(v5_zone_json(FARM, {v5_subzone_json(0, 1, 1,
                                                          {v5_layer_json(reference_rows(
                                                                  1, 1, "unknown:0,0"))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsMalformedTileReferences) {
    EXPECT_FALSE(load(v5_zone_json(FARM, {v5_subzone_json(0, 1, 1,
                                                          {v5_layer_json(reference_rows(
                                                                  1, 1, "ground:0,0invalid"))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, V5RejectsTileMatricesWithIncorrectDimensions) {
    EXPECT_FALSE(load(v5_zone_json(FARM, {v5_subzone_json(0, 2, 2,
                                                          {v5_layer_json(reference_rows(
                                                                  2, 1, "ground:0,0"))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, ADungeonLoadsOneSubzonePerLevel) {
    const auto level = [](int id) {
        return subzone_json(id, {layer_json(GROUND, rows_with(4, 3, GRASS))});
    };

    const auto zone = load(zone_json(DUNGEON, 4, 3, {level(0), level(1), level(2)}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_type(), ZoneType::DUNGEON);
    EXPECT_EQ(static_cast<int>(zone->get_subzone(0).get_id()), 0);
    EXPECT_EQ(static_cast<int>(zone->get_subzone(1).get_id()), 1);
    EXPECT_EQ(static_cast<int>(zone->get_subzone(2).get_id()), 2);
}

TEST_F(ZoneLoaderTest, ASubzoneCanHaveSeveralLayers) {
    const auto zone = load(zone_json(
            FARM, 4, 3,
            {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS)),
                              layer_json(STRUCTURES, rows_with(4, 3, 0, 2, 1, COBBLE))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 2, 1).get_type(), TileType::GRASS);
    EXPECT_EQ(zone->get_tile(0, LayerType::STRUCTURES, 2, 1).get_type(), TileType::COBBLE);
}

/*
    Orientación de los tiles: la fila del JSON es la y, la columna es la x.
    Un tile distinto en (x=2, y=1) detecta si el loader transpone los ejes.
*/
TEST_F(ZoneLoaderTest, TilesAreReadAsRowIsYAndColumnIsX) {
    const auto zone = load(zone_json(
            FARM, 4, 3,
            {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS, 2, 1, COBBLE))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 2, 1).get_type(), TileType::COBBLE);
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 1, 2).get_type(), TileType::GRASS);
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 0, 0).get_type(), TileType::GRASS);
}

TEST_F(ZoneLoaderTest, TheLastTileOfTheZoneIsLoaded) {
    const auto zone = load(zone_json(
            FARM, 4, 3,
            {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS, 3, 2, COBBLE))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, LayerType::LAND, 3, 2).get_type(), TileType::COBBLE);
}

/*
    ZoneLoader: triggers
*/
TEST_F(ZoneLoaderTest, ATriggerKeepsItsDestination) {
    const auto zone =
            load(zone_json(FARM, 10, 8,
                           {subzone_json(0, {layer_json(GROUND, rows_with(10, 8, GRASS))},
                                         {trigger_json(8, 6, HOUSE, /*to_level=*/0, 7, 5)})}));

    ASSERT_TRUE(zone.has_value());
    const auto& target = zone->get_subzone(0).get_target(TilePosition(8, 6));
    EXPECT_EQ(target.get_zone(), ZoneType::HOUSE);
    EXPECT_EQ(static_cast<int>(target.get_subzone()), 0);
    EXPECT_EQ(target.get_x(), 7u);
    EXPECT_EQ(target.get_y(), 5u);
}

TEST_F(ZoneLoaderTest, SeveralTriggersAreLoadedIndependently) {
    const auto zone = load(zone_json(FARM, 10, 8,
                                     {subzone_json(0, {layer_json(GROUND, rows_with(10, 8, GRASS))},
                                                   {trigger_json(1, 1, HOUSE, 0, 2, 2),
                                                    trigger_json(5, 5, DUNGEON, 1, 9, 9)})}));

    ASSERT_TRUE(zone.has_value());
    const auto& first = zone->get_subzone(0).get_target(TilePosition(1, 1));
    const auto& second = zone->get_subzone(0).get_target(TilePosition(5, 5));
    EXPECT_EQ(first.get_zone(), ZoneType::HOUSE);
    EXPECT_EQ(second.get_zone(), ZoneType::DUNGEON);
    EXPECT_EQ(static_cast<int>(second.get_subzone()), 1);
}

/*
    ZoneLoader: archivos inválidos (el loader devuelve nullopt)
*/
TEST_F(ZoneLoaderTest, AMissingFileIsRejected) {
    EXPECT_FALSE(loader.load_zone_from_path(dir / "does_not_exist.json").has_value());
}

TEST_F(ZoneLoaderTest, AMalformedJsonIsRejected) {
    EXPECT_FALSE(load("{ \"type\": 0, \"width\": ").has_value());
}

TEST_F(ZoneLoaderTest, AnEmptyFileIsRejected) { EXPECT_FALSE(load("").has_value()); }

TEST_F(ZoneLoaderTest, AZoneWithoutWidthIsRejected) {
    EXPECT_FALSE(load("{\"format_version\":2,\"type\":0,\"height\":3,\"tile_size\":16,"
                      "\"subzones\":[]}")
                         .has_value());
}

TEST_F(ZoneLoaderTest, AZoneWithoutSubzonesKeyIsRejected) {
    EXPECT_FALSE(load("{\"format_version\":2,\"type\":0,\"width\":4,\"height\":3,"
                      "\"tile_size\":16}")
                         .has_value());
}

TEST_F(ZoneLoaderTest, ADuplicatedSubzoneIdIsRejected) {
    const auto repeated = subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS))});

    EXPECT_FALSE(load(zone_json(FARM, 4, 3, {repeated, repeated})).has_value());
}

TEST_F(ZoneLoaderTest, ADuplicatedLayerTypeInASubzoneIsRejected) {
    const auto repeated = layer_json(GROUND, rows_with(4, 3, GRASS));

    EXPECT_FALSE(load(zone_json(FARM, 4, 3, {subzone_json(0, {repeated, repeated})})).has_value());
}

/*
    ZoneLoader: validaciones que conviene tener (hoy el loader NO las hace).
    Están DISABLED para que no rompan la corrida: sacales el prefijo DISABLED_
    a medida que las implementes.
*/
TEST_F(ZoneLoaderTest, ARowCountDifferentFromTheHeightIsRejected) {
    // width 4, height 3, pero la capa trae 2 filas
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 2, GRASS))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, ARowLengthDifferentFromTheWidthIsRejected) {
    // width 4, height 3, pero cada fila trae 3 tiles
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(3, 3, GRASS))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, AZoneWithZeroDimensionsIsRejected) {
    EXPECT_FALSE(
            load(zone_json(FARM, 0, 0, {subzone_json(0, {layer_json(GROUND, "[]")})})).has_value());
}

TEST_F(ZoneLoaderTest, ATileTypeOutOfTheEnumIsRejected) {
    const int invalid = static_cast<int>(TileType::COUNT);
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS, 1, 1,
                                                                               invalid))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_ATriggerOutsideTheZoneIsRejected) {
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS))},
                                              {trigger_json(50, 50, HOUSE, 0, 0, 0)})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_TwoTriggersOnTheSamePositionAreRejected) {
    EXPECT_FALSE(load(zone_json(FARM, 10, 8,
                                {subzone_json(0, {layer_json(GROUND, rows_with(10, 8, GRASS))},
                                              {trigger_json(2, 2, HOUSE, 0, 1, 1),
                                               trigger_json(2, 2, DUNGEON, 0, 3, 3)})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, AnUnsupportedFormatVersionIsRejected) {
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS))})},
                                /*version=*/3))
                         .has_value());
}

/*
    MapLoader: carga correcta
    Las zonas se escriben como archivos al lado del map.json, porque el loader las
    busca relativas a la carpeta del mapa.
*/
TEST_F(MapLoaderTest, ALoadedMapKeepsItsIdAndName) {
    write("farm.json", simple_zone(FARM));

    const auto map = load(map_json(7, "Valle", {"farm.json"}));

    ASSERT_TRUE(map.has_value());
    EXPECT_EQ(static_cast<int>(map->get_id()), 7);
    EXPECT_EQ(map->get_name(), "Valle");
}

TEST_F(MapLoaderTest, LoadsV5MapAndPreservesZoneDataForConsumers) {
    const auto subzone = v5_subzone_json(0, 2, 1,
                                         {v5_layer_json(reference_rows(2, 1, "ground:0,0")),
                                          v5_layer_json(reference_rows(2, 1, "water:1,0"))},
                                         {trigger_json(1, 0, HOUSE, 0, 1, 0)}, {"01"},
                                         {prefab_placement_json(1, "pine_tree_3", "trees", 1, 0)});
    write("farm.json", v5_zone_json(FARM, {subzone}));

    const auto map = load(map_json(7, "Valle", {"farm.json"}));

    ASSERT_TRUE(map.has_value());
    const auto& zone = map->get_zone(ZoneType::FARM);
    EXPECT_EQ(zone.get_dimensions(0).get_width(), 2u);
    EXPECT_EQ(zone.get_dimensions(0).get_height(), 1u);
    EXPECT_EQ(zone.get_tile(0, LayerType::LAND, 0, 0).get_id(), 1u);
    EXPECT_TRUE(zone.get_subzone(0).is_collision_blocked(1, 0));
    ASSERT_EQ(zone.get_subzone(0).get_prefab_placements().size(), 1u);
    EXPECT_EQ(zone.get_subzone(0).get_prefab_placements().front().prefab_id, "pine_tree_3");
    const auto& target = zone.get_subzone(0).get_target(TilePosition(1, 0));
    EXPECT_EQ(target.get_zone(), ZoneType::HOUSE);
}

TEST_F(MapLoaderTest, EveryZoneListedIsLoadedAndIndexedByItsType) {
    write("farm.json", simple_zone(FARM));
    write("house.json", simple_zone(HOUSE));
    write("dungeon.json", simple_zone(DUNGEON));

    const auto map = load(map_json(1, "Valle", {"farm.json", "house.json", "dungeon.json"}));

    ASSERT_TRUE(map.has_value());
    EXPECT_EQ(map->get_zone(ZoneType::FARM).get_type(), ZoneType::FARM);
    EXPECT_EQ(map->get_zone(ZoneType::HOUSE).get_type(), ZoneType::HOUSE);
    EXPECT_EQ(map->get_zone(ZoneType::DUNGEON).get_type(), ZoneType::DUNGEON);
}

TEST_F(MapLoaderTest, ZonePathsAreRelativeToTheMapFile) {
    write("zones/farm.json", simple_zone(FARM));

    const auto map = load(map_json(1, "Valle", {"zones/farm.json"}));

    ASSERT_TRUE(map.has_value());
    EXPECT_EQ(map->get_zone(ZoneType::FARM).get_type(), ZoneType::FARM);
}

/*
    MapLoader: archivos inválidos (el loader devuelve nullopt)
*/
TEST_F(MapLoaderTest, AMissingMapFileIsRejected) {
    EXPECT_FALSE(loader.load_map(dir / "no_map.json").has_value());
}

TEST_F(MapLoaderTest, AMalformedMapJsonIsRejected) {
    EXPECT_FALSE(load("{ \"id\": 1, \"name\": ").has_value());
}

TEST_F(MapLoaderTest, AMapWithoutZonesKeyIsRejected) {
    EXPECT_FALSE(load("{\"id\":1,\"name\":\"Valle\"}").has_value());
}

TEST_F(MapLoaderTest, AMapWithInvalidRequiredFieldTypesIsRejected) {
    EXPECT_FALSE(load(R"({"id":"1","name":"Valle","zones":[]})").has_value());
    EXPECT_FALSE(load(R"({"id":1,"name":5,"zones":[]})").has_value());
    EXPECT_FALSE(load(R"({"id":1,"name":"Valle","zones":{}})").has_value());
    EXPECT_FALSE(load(R"({"id":256,"name":"Valle","zones":[{"file":"farm.json"}]})").has_value());
}

TEST_F(MapLoaderTest, AMapWithInvalidZoneEntryTypesIsRejected) {
    EXPECT_FALSE(load(R"({"id":1,"name":"Valle","zones":[{"file":5}]})").has_value());
    EXPECT_FALSE(load(R"({"id":1,"name":"Valle","zones":[null]})").has_value());
}

TEST_F(MapLoaderTest, AMapWithoutNameIsRejected) {
    write("farm.json", simple_zone(FARM));

    EXPECT_FALSE(load("{\"id\":1,\"zones\":[{\"file\":\"farm.json\"}]}").has_value());
}

TEST_F(MapLoaderTest, AMapWithoutIdIsRejected) {
    write("farm.json", simple_zone(FARM));

    EXPECT_FALSE(load("{\"name\":\"Valle\",\"zones\":[{\"file\":\"farm.json\"}]}").has_value());
}

TEST_F(MapLoaderTest, AZoneEntryWithoutFileIsRejected) {
    EXPECT_FALSE(load("{\"id\":1,\"name\":\"Valle\",\"zones\":[{}]}").has_value());
}

TEST_F(MapLoaderTest, AZoneFileThatDoesNotExistIsRejected) {
    EXPECT_FALSE(load(map_json(1, "Valle", {"missing.json"})).has_value());
}

TEST_F(MapLoaderTest, AZonePathThatIsADirectoryIsRejected) {
    fs::create_directories(dir / "farm.json");

    EXPECT_FALSE(load(map_json(1, "Valle", {"farm.json"})).has_value());
}

TEST_F(MapLoaderTest, AnInvalidZoneFileMakesTheWholeMapFail) {
    write("farm.json", simple_zone(FARM));
    write("house.json", "{ not a json");

    EXPECT_FALSE(load(map_json(1, "Valle", {"farm.json", "house.json"})).has_value());
}

TEST_F(MapLoaderTest, TwoFilesWithTheSameZoneTypeAreRejected) {
    write("farm_a.json", simple_zone(FARM));
    write("farm_b.json", simple_zone(FARM));

    EXPECT_FALSE(load(map_json(1, "Valle", {"farm_a.json", "farm_b.json"})).has_value());
}

TEST_F(MapLoaderTest, TheSameFileListedTwiceIsRejected) {
    write("farm.json", simple_zone(FARM));

    EXPECT_FALSE(load(map_json(1, "Valle", {"farm.json", "farm.json"})).has_value());
}

/*
    MapLoader: validaciones que conviene tener (hoy el loader NO las hace).
    La de "falta alguna zona obligatoria" probablemente pertenezca al MapValidator
    (reglas entre zonas), no al loader.
*/
TEST_F(MapLoaderTest, DISABLED_AMapWithNoZonesIsRejected) {
    EXPECT_FALSE(load(map_json(1, "Valle", {})).has_value());
}

TEST_F(MapLoaderTest, DISABLED_AMapIdThatDoesNotFitInAMapIdIsRejected) {
    write("farm.json", simple_zone(FARM));

    EXPECT_FALSE(load(map_json(300, "Valle", {"farm.json"})).has_value());
}
