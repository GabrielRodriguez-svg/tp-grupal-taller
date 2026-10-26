#include "game_map.h"

#include "zone_type.h"


GameMap::GameMap(std::map<ZoneType, Zone>&& zones): manager(std::move(zones)) {}


const Zone& GameMap::get_zone(const ZoneType& zone_type) const {
    return manager.get_zone(zone_type);
}
