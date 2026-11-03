#ifndef __GAME_REQUIREMENTS_H__
#define __GAME_REQUIREMENTS_H__

#include <cstdint>
#include <string>

#include "map/map_info.h"


struct GameRequirements {
    const uint8_t max_players;
    const std::string name;
    const MapID map_id;

    GameRequirements(const uint8_t max_players, const std::string& name, const MapID& map_id):
            max_players(max_players), name(name), map_id(map_id) {}
};

#endif  // __GAME_REQUIREMENTS_H__
