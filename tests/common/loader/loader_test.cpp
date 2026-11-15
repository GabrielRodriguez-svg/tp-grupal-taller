#include <algorithm>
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
#include "../../../server/game/map/game_map.h"
#include "../../../server/game/map/zone.h"

namespace {

namespace fs = std::filesystem;

constexpr int GRASS = static_cast<int>(TileType::GRASS);
constexpr int COBBLE = static_cast<int>(TileType::COBBLE);
constexpr int GROUND = static_cast<int>(LayerType::GROUND);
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

/*
    Base común: cada test trabaja en un directorio temporal propio, donde escribe los
    archivos que necesita. Se borra solo al terminar.
*/
class LoaderTest: public ::testing::Test {
protected:
    fs::path dir;
    JsonManager json_manager;
    Printer printer;  // AJUSTAR: si tu Printer necesita argumentos de construcción

    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() /
              (std::string("loader_") + info->test_suite_name() + "_" + info->name());
        fs::remove_all(dir);
        fs::create_directories(dir);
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
    ZoneLoader loader{json_manager, printer};

    std::optional<Zone> load(const std::string& content) {
        return loader.load_zone_from_path(write("zone.json", content));
    }
};

class MapLoaderTest: public LoaderTest {
protected:
    MapLoader loader{json_manager, printer};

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
    EXPECT_EQ(zone->get_dimensions().get_width(), 4u);  // AJUSTAR nombres de Dimension
    EXPECT_EQ(zone->get_dimensions().get_height(), 3u);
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
    EXPECT_EQ(zone->get_tile(0, LayerType::GROUND, 2, 1).get_type(), TileType::GRASS);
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
    EXPECT_EQ(zone->get_tile(0, LayerType::GROUND, 2, 1).get_type(), TileType::COBBLE);
    EXPECT_EQ(zone->get_tile(0, LayerType::GROUND, 1, 2).get_type(), TileType::GRASS);
    EXPECT_EQ(zone->get_tile(0, LayerType::GROUND, 0, 0).get_type(), TileType::GRASS);
}

TEST_F(ZoneLoaderTest, TheLastTileOfTheZoneIsLoaded) {
    const auto zone = load(zone_json(
            FARM, 4, 3,
            {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS, 3, 2, COBBLE))})}));

    ASSERT_TRUE(zone.has_value());
    EXPECT_EQ(zone->get_tile(0, LayerType::GROUND, 3, 2).get_type(), TileType::COBBLE);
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
    const auto& target = zone->get_subzone(0).get_target(Position(8, 6));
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
    const auto& first = zone->get_subzone(0).get_target(Position(1, 1));
    const auto& second = zone->get_subzone(0).get_target(Position(5, 5));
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
TEST_F(ZoneLoaderTest, DISABLED_ARowCountDifferentFromTheHeightIsRejected) {
    // width 4, height 3, pero la capa trae 2 filas
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 2, GRASS))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_ARowLengthDifferentFromTheWidthIsRejected) {
    // width 4, height 3, pero cada fila trae 3 tiles
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(3, 3, GRASS))})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_AZoneWithZeroDimensionsIsRejected) {
    EXPECT_FALSE(
            load(zone_json(FARM, 0, 0, {subzone_json(0, {layer_json(GROUND, "[]")})})).has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_ATileTypeOutOfTheEnumIsRejected) {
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
    // hoy insert_or_assign pisa el primero en silencio
    EXPECT_FALSE(load(zone_json(FARM, 10, 8,
                                {subzone_json(0, {layer_json(GROUND, rows_with(10, 8, GRASS))},
                                              {trigger_json(2, 2, HOUSE, 0, 1, 1),
                                               trigger_json(2, 2, DUNGEON, 0, 3, 3)})}))
                         .has_value());
}

TEST_F(ZoneLoaderTest, DISABLED_AnUnsupportedFormatVersionIsRejected) {
    EXPECT_FALSE(load(zone_json(FARM, 4, 3,
                                {subzone_json(0, {layer_json(GROUND, rows_with(4, 3, GRASS))})},
                                /*version=*/1))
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
    // el loader lee uint16_t, pero MapID es uint8_t: 300 se trunca en silencio
    write("farm.json", simple_zone(FARM));

    EXPECT_FALSE(load(map_json(300, "Valle", {"farm.json"})).has_value());
}
