#include "map_catalog.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/map/layer_type.h"
#include "common/map/map_info.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"
#include "map/game_map.h"
#include "map/properties.h"
#include "map/runtime/runtime_map.h"
#include "map/runtime/runtime_subzone.h"
#include "map/runtime/runtime_tile.h"
#include "map/runtime/runtime_zone.h"
#include "map/subzone.h"
#include "map/tile_position.h"


MapCatalog::MapCatalog(std::vector<GameMap>&& maps): properties() {
    for (auto&& map: maps) {
        static_available_maps.insert_or_assign(map.get_id(), std::move(map));
    }
}

/*

    Private

*/


RuntimeMap MapCatalog::assemble_runtime_map(const GameMap& map) const {
    std::map<ZoneType, RuntimeZone> all_zones{};

    for (const auto& zone: map.get_all_zones()) {
        all_zones.insert_or_assign(zone->get_type(), assemble_runtime_zone(*zone));
    }

    return RuntimeMap(std::move(all_zones));
}

RuntimeZone MapCatalog::assemble_runtime_zone(const Zone& zone) const {
    std::map<SubzoneID, RuntimeSubzone> all_subzones{};

    for (const auto& subzone: zone.get_all_subzones()) {
        const auto& dimensions = subzone->get_dimensions();
        all_subzones.insert_or_assign(subzone->get_id(),
                                      assemble_runtime_subzone(*subzone, dimensions.get_width(),
                                                               dimensions.get_height()));
    }

    return RuntimeZone(zone.get_type(), std::move(all_subzones));
}

RuntimeSubzone MapCatalog::assemble_runtime_subzone(const SubZone& subzone, uint16_t width,
                                                    uint16_t height) const {
    auto& layer = subzone.get_layer(LayerType::LAND);

    std::map<TilePosition, RuntimeTile> all_tiles{};

    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            auto& tile = layer.get_tile(x, y, width);
            const auto tile_type = tile.get_type();

            if (!tile_type) {
                all_tiles.insert_or_assign(TilePosition(x, y), RuntimeTile{});
                continue;
            }

            const auto tile_prop = properties.get_tile_property(*tile_type);
            if (*tile_type == TileType::SOIL || tile_prop.is_placeable) {
                all_tiles.insert_or_assign(TilePosition(x, y), RuntimeTile{});
            }
        }
    }

    return RuntimeSubzone(subzone.get_id(), std::move(all_tiles));
}


/*

    Public

*/
std::pair<const GameMap&, RuntimeMap> MapCatalog::get_map(const MapID& map_id) const {
    if (const auto& iter = static_available_maps.find(map_id);
        iter != static_available_maps.end()) {

        auto runtime_skelet_map = assemble_runtime_map(iter->second);
        return std::pair<const GameMap&, RuntimeMap>(iter->second, std::move(runtime_skelet_map));
    } else {
        throw MapNotFound();
    }
}

std::vector<MapInfo> MapCatalog::get_maps_available() {
    std::vector<MapInfo> maps;

    for (const auto& [id, map]: static_available_maps) {
        maps.emplace_back(MapInfo{.id = map.get_id(), .name = map.get_name()});
    }
    return maps;
}
