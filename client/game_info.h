#ifndef CLIENT_GAME_INFO_H_
#define CLIENT_GAME_INFO_H_

#include <cstdint>
#include <string>

struct GameInfo {
    uint32_t id;
    std::string name;
    uint8_t players;
    uint8_t max_players;
};

#endif  // CLIENT_GAME_INFO_H_
