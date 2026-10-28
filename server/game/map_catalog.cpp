#include "map_catalog.h"


MapCatalog::MapCatalog() {
    // to do upload all maps available
}

MapSharedPointer MapCatalog::get_map(const MapID& map_id) const {
    const auto& ptr = available_maps.at(map_id);
    // to do, do verification or throw exception
    return ptr;
}

std::vector<MapInfo> MapCatalog::get_maps_available() {
    std::vector<MapInfo> maps;

    for (const auto& [id, ptr]: available_maps) {
        maps.emplace_back(MapInfo{.id = ptr->get_id(), .name = ptr->get_name()});
    }
    return maps;
}
