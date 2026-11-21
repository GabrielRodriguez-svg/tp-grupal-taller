#ifndef __MAP_CATALOG_H__
#define __MAP_CATALOG_H__

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../../common/map/map_info.h"
#include "map/error/map_not_found_error.h"
#include "map/game_map.h"
#include "map/properties.h"
#include "map/runtime/runtime_map.h"
#include "map/runtime/runtime_subzone.h"
#include "map/subzone.h"

class MapCatalog {
private:
    std::map<MapID, GameMap> static_available_maps;
    Properties properties;

    RuntimeMap assemble_runtime_map(const GameMap& static_map) const;

    RuntimeZone assemble_runtime_zone(const Zone& static_zone) const;

    RuntimeSubzone assemble_runtime_subzone(const SubZone& static_subzone, uint16_t width,
                                            uint16_t height) const;

public:
    explicit MapCatalog(std::vector<GameMap>&& maps);

    std::pair<const GameMap&, RuntimeMap> get_map(const MapID& map_id) const;

    std::vector<MapInfo> get_maps_available();
};

#endif  // __MAP_CATALOG_H__
