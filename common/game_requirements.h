#ifndef __GAME_REQUIREMENTS_H__
#define __GAME_REQUIREMENTS_H__

#include <cstdint>
#include <string>


struct GameRequirements {
    const uint8_t max_players;
    const std::string name;

    GameRequirements(const uint8_t max_players, const std::string& name):
            max_players(max_players), name(name) {}
};

#endif  // __GAME_REQUIREMENTS_H__
