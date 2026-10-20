#ifndef __PLAYER_ID_H__
#define __PLAYER_ID_H__

#include <cstdint>

struct PlayerId {
    const uint8_t id;

    explicit PlayerId(const uint8_t id): id(id) {}
};

#endif  // __PLAYER_ID_H__
