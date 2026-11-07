#ifndef __GAME_MAP_H__
#define __GAME_MAP_H__

#include <cstdint>
#include <map>
#include <string>
#include <utility>

#include "../../../common/map/map_info.h"
#include "../../../common/map/zone_type.h"

#include "zone.h"
#include "zone_manager.h"

class GameMap {
private:
    MapID id;
    std::string name;
    ZoneManager manager;

public:
    explicit GameMap(const uint16_t id, const std::string& name, std::map<ZoneType, Zone>&& zones);

    const MapID& get_id() const;

    const std::string& get_name() const;

    const Zone& get_zone(const ZoneType& type) const;
};

#endif  // __GAME_MAP_H__
