#include "game_map.h"

GameMap::GameMap(const uint16_t id, const std::string& name, std::map<ZoneType, Zone>&& zones):
        id(id), name(name), manager(std::move(zones)) {}

const std::string& GameMap::get_name() const { return name; }

const MapID& GameMap::get_id() const { return id; }

const Zone& GameMap::get_zone(const ZoneType& zone_type) const {
    return manager.get_zone(zone_type);
}
