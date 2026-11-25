#ifndef __PLAYERS_ON_MAP_H__
#define __PLAYERS_ON_MAP_H__

#include <string>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/game_operations.h"

struct PlayerOnMap {
    EntityID entity;
    std::string name;
    ZoneType zone;
    SubzoneID subzone;
    float x_position;
    float y_position;

    PlayerOnMap(const EntityID& entity, const std::string& name, const ZoneType& zone,
                const SubzoneID& subzone, const float& x_position, const float& y_position):
            entity(entity),
            name(name),
            zone(zone),
            subzone(subzone),
            x_position(x_position),
            y_position(y_position) {}
};

struct PlayersOnMapDTO {
    std::vector<PlayerOnMap> all_players_on_map;

    explicit PlayersOnMapDTO(std::vector<PlayerOnMap>&& all_players_on_map):
            all_players_on_map(std::move(all_players_on_map)) {}
};

#endif  // __PLAYERS_ON_MAP_H__
