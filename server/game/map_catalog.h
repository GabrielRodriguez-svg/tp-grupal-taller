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

class MapCatalog {
private:
    std::map<MapID, GameMap> available_maps;

public:
    explicit MapCatalog(std::vector<GameMap>&& maps);

    const GameMap& get_map(const MapID& map_id) const;

    std::vector<MapInfo> get_maps_available();
};

#endif  // __MAP_CATALOG_H__
