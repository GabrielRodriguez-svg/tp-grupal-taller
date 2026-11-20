#ifndef __GAME_INFO_H__
#define __GAME_INFO_H__

#include <cstdint>
#include <string>

#include "../../../common/constants.h"

// game info para listar los games, no para los resume games
struct GameInfo {
    GameID game_id;
    std::string game_name;
    bool is_multiplayer;
    uint8_t current;
    uint8_t required;

    GameInfo(const GameID game_id, const std::string& game_name, const bool multiplayer,
             const uint8_t current, const uint8_t required):
            game_id(game_id),
            game_name(game_name),
            is_multiplayer(multiplayer),
            current(current),
            required(required) {}
};

#endif  // __GAME_INFO_H__
