#ifndef __GAME_INFO_H__
#define __GAME_INFO_H__

#include <cstdint>
#include <string>

// game info para listar los games, no para los resume games
struct GameInfo {
    uint8_t game_id;
    std::string game_name;
    uint8_t current;
    uint8_t required;
    bool is_multiplayer;

    GameInfo(const uint16_t game_id, const std::string& game_name, const uint8_t current,
             const uint8_t required, const bool multiplayer):
            game_id(game_id),
            game_name(game_name),
            current(current),
            required(required),
            is_multiplayer(multiplayer) {}
};

#endif  // __GAME_INFO_H__
