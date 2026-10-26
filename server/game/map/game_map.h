#ifndef __GAME_MAP_H__
#define __GAME_MAP_H__

#include <map>
#include <utility>

#include "zone.h"
#include "zone_manager.h"
#include "zone_type.h"

class GameMap {
private:
    ZoneManager manager;

public:
    explicit GameMap(std::map<ZoneType, Zone>&& zones);

    const Zone& get_zone(const ZoneType& type) const;
};

#endif  // __GAME_MAP_H__
