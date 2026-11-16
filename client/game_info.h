#ifndef CLIENT_GAME_INFO_H_
#define CLIENT_GAME_INFO_H_

#include <cstdint>
#include <string>

#include "../common/constants.h"

struct GameInfo {
    GameID id;
    std::string name;
    bool multiplayer;
    uint8_t players;
    uint8_t max_players;
};

#endif  // CLIENT_GAME_INFO_H_
