#ifndef __PLAYER_ID_H__
#define __PLAYER_ID_H__

#include <cstdint>

struct PlayerID {
    const uint8_t id;

    explicit PlayerID(const uint8_t id): id(id) {}

    bool operator==(const PlayerID&) const = default;
    // auto operator<=>(const PlayerID&) const = default;
};

#endif  // __PLAYER_ID_H__
