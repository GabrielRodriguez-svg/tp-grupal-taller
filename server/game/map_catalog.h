#ifndef __MAP_CATALOG_H__
#define __MAP_CATALOG_H__

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "map/game_map.h"

using MapSharedPointer = std::shared_ptr<GameMap>;
using MapID = uint16_t;

struct MapInfo {
    MapID id;
    std::string name;
};

class MapCatalog {
private:
    std::map<MapID, MapSharedPointer> available_maps;

public:
    MapCatalog();

    MapSharedPointer get_map(const MapID& map_id) const;

    std::vector<MapInfo> get_maps_available();
};

#endif  // __MAP_CATALOG_H__
