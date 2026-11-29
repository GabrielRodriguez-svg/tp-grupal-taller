#ifndef __DIRECTION_H__
#define __DIRECTION_H__

#include <cstdint>

#include "game_operations.h"

enum class Direction : uint8_t {
    NONE = 0x00,
    UP = 0x01,
    DOWN = 0x02,
    LEFT = 0x03,
    RIGHT = 0x04,
    COUNT
};

#endif  // __DIRECTION_H__
