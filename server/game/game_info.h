#ifndef __GAME_INFO_H__
#define __GAME_INFO_H__

#include <cstdint>
#include <string>

class GameInfo {
private:
    const uint8_t active_players;
    const uint8_t max_players;
    const std::string game_name;
    const bool multiplayer;

public:
    GameInfo(const uint8_t active, const uint8_t max, const std::string& name,
             const bool multiplayer);

    uint8_t get_players() const;

    uint8_t get_max_players() const;

    std::string get_name() const;

    bool is_multiplayer();
};

#endif  // __GAME_INFO_H__
