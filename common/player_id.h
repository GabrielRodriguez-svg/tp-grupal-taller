#ifndef __PLAYER_ID_H__
#define __PLAYER_ID_H__

#include <cstdint>

struct PlayerID {
    const uint8_t id;

    auto operator<=>(const PlayerID&) const = default;

    explicit PlayerID(const uint8_t id): id(id) {}
};

#endif  // __PLAYER_ID_H__
