#include "map_catalog.h"

#include "map/game_map.h"


MapCatalog::MapCatalog(std::vector<GameMap>&& maps) {
    for (auto&& map: maps) {
        available_maps.insert_or_assign(map.get_id(), std::move(map));
    }
}

const GameMap& MapCatalog::get_map(const MapID& map_id) const {
    if (const auto& iter = available_maps.find(map_id); iter != available_maps.end()) {
        return iter->second;
    } else {
        throw MapNotFound();
    }
}

std::vector<MapInfo> MapCatalog::get_maps_available() {
    std::vector<MapInfo> maps;

    for (const auto& [id, map]: available_maps) {
        maps.emplace_back(MapInfo{.id = map.get_id(), .name = map.get_name()});
    }
    return maps;
}
