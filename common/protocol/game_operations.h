#ifndef __GAME_OPERATIONS_H__
#define __GAME_OPERATIONS_H__

#include <cstdint>

enum class GameOperation : uint8_t {
    MOVE_LEFT = 0x10,
    MOVE_RIGHT = 0x11,
    MOVE_UP = 0x12,
    MOVE_DOWN = 0x13
};

#endif  // __GAME_OPERATIONS_H__
